#!/usr/bin/env python3
"""Verify home-order slot initialization using the original x86 instructions."""

import argparse
import hashlib
from zipfile import ZipFile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16
from unicorn.x86_const import (
    UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_CS,
    UC_X86_REG_DS, UC_X86_REG_SP, UC_X86_REG_SS,
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive")
    args = parser.parse_args()
    with ZipFile(args.archive) as archive:
        member = next(n for n in archive.namelist() if n.lower().endswith("/2200ad.exe"))
        game = archive.read(member)
    if len(game) != 54391 or hashlib.sha256(game).hexdigest() != (
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"):
        raise SystemExit("English executable identity mismatch")
    cpu = Uc(UC_ARCH_X86, UC_MODE_16)
    cpu.mem_map(0, 0x100000)
    base = 0x10000
    cpu.mem_write(base + 0x100, game)
    for reg in (UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_SS):
        cpu.reg_write(reg, 0x1000)
    cpu.reg_write(UC_X86_REG_SP, 0xf000)
    cpu.reg_write(UC_X86_REG_BX, 0x4088)
    # Test stack contains the saved SI and DS.
    cpu.mem_write(0x1f000, bytes.fromhex("04000010"))
    cpu.mem_write(base + 4, bytes([6]))
    cpu.emu_start(base + 0xb23b, base + 0xb269, count=100)

    def word(offset):
        return int.from_bytes(cpu.mem_read(base + offset, 2), "little")

    assert word(0x4088) == 4 and word(0x408a) == 0x86
    assert cpu.mem_read(base + 4 + 0x0f, 1) == bytes([0])
    assert cpu.mem_read(base + 4 + 0x1a, 1) == bytes([8])
    assert word(4 + 0x1c) == (0x4088 - 0x12cc) & 0xffff
    assert word(4 + 0x10) == 45 and word(4 + 0x12) == 0
    assert cpu.reg_read(UC_X86_REG_AX) == 45 and cpu.reg_read(UC_X86_REG_CX) == 0
    print("Verified original home-order slot initialization")


if __name__ == "__main__":
    main()
