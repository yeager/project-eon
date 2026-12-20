#!/usr/bin/env python3
"""Stage the installed SDL_image and SDL_ttf ELF closures for an AppImage.

Run only on the newly installed AppDir. The host glibc and its loader remain
system requirements. No build-tree or system library is modified.
"""

import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess


SDL_LIBRARIES = {"libSDL3.so.0", "libSDL3_image.so.0", "libSDL3_ttf.so.0"}
# glibc components must come from the host, along with its ELF interpreter.
HOST_LIBRARY = re.compile(
    r"^(?:ld-linux[^/]*|ld64[^/]*|lib(?:c|m|pthread|dl|rt|resolv|util|anl|"
    r"nss_[A-Za-z0-9_]+)\.so(?:\.[0-9]+)*)$")
RESOLVED = re.compile(r"^\s*(\S+)\s+=>\s+(.+?)\s+\(0x[0-9a-fA-F]+\)\s*$")


def loader_dependencies(binary):
    env = os.environ.copy()
    for key in ("LD_LIBRARY_PATH", "LD_PRELOAD", "LD_AUDIT"):
        env.pop(key, None)
    env["LC_ALL"] = "C"
    result = subprocess.run(["ldd", str(binary)], check=True, text=True,
                            capture_output=True, env=env)
    dependencies = {}
    for line in result.stdout.splitlines():
        if "=> not found" in line:
            raise RuntimeError(f"Unresolved dependency for {binary}: {line.strip()}")
        match = RESOLVED.match(line)
        if not match:
            if "=>" in line:
                raise RuntimeError(f"Unrecognized loader output: {line}")
            continue
        name, path = match.groups()
        if "/" in name or not Path(path).is_absolute():
            raise RuntimeError(f"Invalid loader dependency: {line}")
        dependencies[name] = Path(path)
    if not dependencies:
        raise RuntimeError(f"No ELF dependencies found for {binary}")
    return dependencies


def installed_paths(prefix):
    executable = prefix / "bin/project-eon"
    candidates = list(prefix.glob("lib*/**/project-eon/libSDL3_ttf.so.0"))
    if len(candidates) != 1 or not executable.is_file():
        raise RuntimeError("Expected one installed SDL_ttf and the installed executable")
    return executable, candidates[0]


def verify(prefix):
    executable, ttf = installed_paths(prefix)
    directory = ttf.parent
    dependencies = library_dependencies(directory)
    resolved = loader_dependencies(executable)
    for name in sorted(set(dependencies) | SDL_LIBRARIES):
        if HOST_LIBRARY.fullmatch(name):
            continue
        target = directory / name
        if (not target.is_file() or name not in resolved
                or resolved[name].resolve() != target.resolve()):
            raise RuntimeError(f"Runtime did not resolve from AppDir: {name}")


def library_dependencies(directory):
    dependencies = {}
    for name in ("libSDL3_image.so.0", "libSDL3_ttf.so.0"):
        closure = loader_dependencies(directory / name)
        if name == "libSDL3_image.so.0" and not any(
                re.fullmatch(r"libpng[0-9]*\.so\.[0-9]+", soname) for soname in closure):
            raise RuntimeError("SDL_image must link libpng for AppImage packaging")
        for soname, path in closure.items():
            if soname in dependencies and dependencies[soname].resolve() != path.resolve():
                raise RuntimeError(f"Conflicting runtime resolutions for {soname}")
            dependencies[soname] = path
    return dependencies


def stage(prefix):
    _, ttf = installed_paths(prefix)
    directory = ttf.parent
    dependencies = library_dependencies(directory)
    planned = []
    for name, source in sorted(dependencies.items()):
        if name in SDL_LIBRARIES or HOST_LIBRARY.fullmatch(name):
            continue
        target = directory / name
        if target.exists() or target.is_symlink():
            raise RuntimeError(f"Refusing to overwrite an existing runtime: {target}")
        if not source.is_file():
            raise RuntimeError(f"Missing runtime library: {source}")
        planned.append((source, target))
    for source, target in planned:
        shutil.copyfile(source, target)
        target.chmod(0o755)
        subprocess.run(["patchelf", "--set-rpath", "$ORIGIN", str(target)], check=True)
    verify(prefix)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify", action="store_true", help="check an existing AppDir without modifying it")
    parser.add_argument("prefix", type=Path)
    args = parser.parse_args()
    (verify if args.verify else stage)(args.prefix.resolve())


if __name__ == "__main__":
    main()
