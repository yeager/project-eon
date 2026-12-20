#!/usr/bin/env python3
"""Verify the bounded Millennium post-GX sprite prefix in read-only media."""

import argparse
import hashlib
import json
from pathlib import Path

from compare_millennium_pcrecomp_index import verified_image


def audit_prefix(image):
    if len(image) < 0x799A - 0x100:
        raise ValueError("truncated image")
    from capstone import CS_ARCH_X86, CS_MODE_16, Cs
    from capstone.x86_const import X86_INS_CALL, X86_OP_IMM

    decoder = Cs(CS_ARCH_X86, CS_MODE_16)
    decoder.detail = True
    windows = []
    for start, size in ((0x7994, 6), (0x6A76, 0x9C)):
        code = image[start - 0x100:start - 0x100 + size]
        instructions = list(decoder.disasm(code, start))
        if sum(i.size for i in instructions) != size:
            raise ValueError("incomplete instruction window")
        calls = [
            {"address": i.address, "target": i.operands[0].imm & 0xFFFF}
            for i in instructions
            if i.id == X86_INS_CALL and len(i.operands) == 1
            and i.operands[0].type == X86_OP_IMM
        ]
        windows.append({"runtime_start": start, "file_offset": start - 0x100,
                        "size": size, "sha256": hashlib.sha256(code).hexdigest(),
                        "instruction_count": len(instructions), "direct_calls": calls})
    if windows[0]["direct_calls"] != [
            {"address": 0x7994, "target": 0x6A76},
            {"address": 0x7997, "target": 0x5BF5}]:
        raise ValueError("unexpected caller edges")
    if windows[1]["direct_calls"] != [{"address": 0x6B0F, "target": 0x0124}]:
        raise ValueError("unexpected sprite service edge")
    return {"windows": windows, "scope": "static instruction boundaries only"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    args = parser.parse_args()
    print(json.dumps(audit_prefix(verified_image(args.archive)), indent=2))


if __name__ == "__main__":
    main()
