"""Run the Atari regression with a supplied, hash-verified disk in memory."""

import hashlib
import pathlib
import subprocess
import sys
import zipfile


DISK_SIZE = 819200
DISK_SHA256 = "3f090651ee586cf32a3f37f41b748ba36c78799e7bf761b66ddca2352579afe7"
MAX_ARCHIVE_BYTES = 64 * 1024 * 1024
MAX_DIRECTORY_ENTRIES = 16384


def main() -> int:
    executable, directory = sys.argv[1:]
    root = pathlib.Path(directory)
    if not root.is_dir():
        return 77

    def run_if_verified(data: bytes) -> int | None:
        if len(data) == DISK_SIZE and hashlib.sha256(data).hexdigest() == DISK_SHA256:
            return subprocess.run([executable, "--stdin-exact-disk"], input=data, check=False).returncode
        return None

    paths = []
    for path in root.iterdir():
        if len(paths) == MAX_DIRECTORY_ENTRIES:
            return 77
        paths.append(path)
    for path in sorted(paths):
        if not path.is_file() or path.is_symlink():
            continue
        if path.suffix.lower() in {".st", ".img"} and path.stat().st_size == DISK_SIZE:
            result = run_if_verified(path.read_bytes())
            if result is not None:
                return result
        elif path.suffix.lower() == ".zip" and path.stat().st_size <= MAX_ARCHIVE_BYTES:
            try:
                with zipfile.ZipFile(path) as archive:
                    entries = archive.infolist()
                    if len(entries) > 4096:
                        continue
                    for entry in entries:
                        if entry.file_size != DISK_SIZE or entry.flag_bits & 1:
                            continue
                        result = run_if_verified(archive.read(entry))
                        if result is not None:
                            return result
            except (OSError, zipfile.BadZipFile, RuntimeError, NotImplementedError):
                continue
    return 77


if __name__ == "__main__":
    sys.exit(main())
