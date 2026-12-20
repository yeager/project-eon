#!/usr/bin/env python3
"""Create a small synthetic seed corpus for the archive parser fuzzer."""

import argparse
import io
from pathlib import Path
import struct
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    directory = parser.parse_args().directory
    directory.mkdir(parents=True, exist_ok=True)
    seeds = {}
    for method in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
        output = io.BytesIO()
        with zipfile.ZipFile(output, "w") as archive:
            entry = zipfile.ZipInfo("a", (2020, 1, 1, 0, 0, 0))
            entry.compress_type = method
            archive.writestr(entry, bytes(range(128)))
        seeds[f"synthetic-zip-{method}"] = output.getvalue()
    stx = bytearray(176)
    stx[:4] = b"RSY\0"
    struct.pack_into("<H", stx, 4, 3)
    stx[10] = 1
    struct.pack_into("<I", stx, 16, 160)
    struct.pack_into("<H", stx, 24, 1)
    stx[42] = 1
    stx[48:] = bytes(range(128))
    seeds["synthetic-stx"] = stx
    for name in seeds:
        if (directory / name).exists():
            parser.error(f"Seed already exists: {directory / name}")
    for name, data in seeds.items():
        with (directory / name).open("xb") as output:
            output.write(data)


if __name__ == "__main__":
    main()
