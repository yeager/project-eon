"""Verify bounded text projections against source-CPU transcript hashes."""
import hashlib
import subprocess
import sys
import zipfile
from pathlib import Path


def main():
    executable, archive_path, kind = sys.argv[1:]
    if not Path(archive_path).is_file():
        return 77
    with zipfile.ZipFile(archive_path) as archive:
        members = archive.infolist()
        if len(members) != 1 or members[0].file_size != 0xB4000:
            return 77
        disk = archive.read(members[0])
    if hashlib.sha256(disk).hexdigest() != (
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
    ):
        return 77
    intro = bytearray()
    for track in range(0x55800 // 0x1200, (0x55800 + 0x5E600 + 0x11FF) // 0x1200):
        offset = ((track % 80) * 2 + track // 80) * 0x1200
        intro.extend(disk[offset:offset + 0x1200])
    intro = intro[0x55800 % 0x1200:][:0x5E600]
    if hashlib.sha256(intro).hexdigest() != (
        "9e46e07edcfd2c2058fc44bfc949a1e98f584919ebad29942f3f28d1bd1f542b"
    ):
        return 1
    expected = {
        "glyph": "726ef112c90a7f18eeec6cd28cf487f28c09a09001219101ae179c52c47deefd",
        "commands": "e18f8b59d69664491966920f437cd901bb3b7ce8fd20c91c22615bdf5a355b30",
    }
    result = subprocess.run([executable], input=intro, capture_output=True, check=True)
    if result.stdout.decode().strip() != expected[kind]:
        print("Native text transcript differs from the source CPU transcript", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
