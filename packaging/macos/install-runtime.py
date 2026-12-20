#!/usr/bin/env python3
"""Install and relocate the non-system dylib closure of the desktop executable."""

import os
from pathlib import Path
import shutil
import subprocess
import sys


def output(*args):
    return subprocess.check_output(args, text=True)


def run(*args):
    subprocess.run(args, check=True)


def rpaths(binary):
    lines = output("otool", "-l", str(binary)).splitlines()
    return [line.strip().split(" (offset ", 1)[0][5:]
            for line in lines if line.strip().startswith("path ")]


def main():
    executable = Path(sys.argv[1]).absolute()
    destination = Path(sys.argv[2]).absolute()
    search = [Path(p) for p in sys.argv[3:]]
    stage = executable.parent.parent
    target_parents = [destination, *destination.parents, executable, *executable.parents]
    if any(path.is_symlink() for path in target_parents if path == stage or stage in path.parents):
        raise RuntimeError("Runtime installation targets must not be symbolic links")
    destination.mkdir(parents=True, exist_ok=True)
    copied = {}

    def expand(value, source):
        if value.startswith("@loader_path/"):
            return source.parent / value.removeprefix("@loader_path/")
        if value.startswith("@executable_path/"):
            return executable.parent / value.removeprefix("@executable_path/")
        return Path(value)

    def resolve(reference, source):
        if reference.startswith("@rpath/"):
            suffix = reference.removeprefix("@rpath/")
            candidates = [expand(p, source) / suffix for p in rpaths(source)]
            candidates += [p / suffix for p in search]
        else:
            candidates = [expand(reference, source)]
        for candidate in candidates:
            if candidate.is_file():
                return candidate.resolve()
        raise RuntimeError(f"Cannot resolve {reference} from {source}")

    def visit(source, installed):
        own = output("otool", "-D", str(source)).splitlines()
        own_id = own[1].strip() if len(own) > 1 else ""
        dependencies = output("otool", "-L", str(source)).splitlines()[1:]
        for line in dependencies:
            reference = line.strip().split(" (compatibility version ", 1)[0]
            if reference == own_id or reference.startswith(("/usr/lib/", "/System/")):
                continue
            original = resolve(reference, source)
            name = Path(reference).name
            if name in copied and copied[name] != original:
                raise RuntimeError(f"Conflicting dylib names: {name}")
            target = destination / name
            if name not in copied:
                if target.is_symlink():
                    raise RuntimeError(f"Refusing symbolic-link runtime target: {target}")
                copied[name] = original
                # CMake may leave an up-to-date installed executable in place.
                # Its rewritten references already resolve to the private copy.
                if original != target.resolve():
                    shutil.copyfile(original, target)
                    target.chmod(0o644)
                    run("install_name_tool", "-id", "@loader_path/" + name, str(target))
                visit(original, target)
            relative = os.path.relpath(target, installed.parent)
            run("install_name_tool", "-change", reference, "@loader_path/" + relative, str(installed))
        # Mach-O changes invalidate the original code signature on Apple Silicon.
        run("codesign", "--force", "--sign", "-", str(installed))

    visit(executable, executable)


if __name__ == "__main__":
    main()
