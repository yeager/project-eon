#!/usr/bin/env python3
"""Verify bounded target callback branches against the English DOS executable."""

import argparse
import hashlib
from pathlib import Path
from zipfile import ZipFile, is_zipfile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_CS, UC_X86_REG_DS,
    UC_X86_REG_SS, UC_X86_REG_SP, UC_X86_REG_IP)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    path = parser.parse_args().game
    if is_zipfile(path):
        with ZipFile(path) as archive:
            entries = [e for e in archive.infolist() if e.filename.lower().endswith("/2200ad.exe")]
            if len(entries) != 1 or entries[0].file_size != 54391:
                raise SystemExit("Expected one bounded English executable")
            game = archive.read(entries[0])
    else:
        with path.open("rb") as stream:
            game = stream.read(54392)
    if len(game) != 54391 or hashlib.sha256(game).hexdigest() != (
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"):
        raise SystemExit("English executable identity mismatch")
    for entry, choice, destination in ((0xb886, 0, 0xb0c0), (0xb88a, 1, 0xb8b3)):
        cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        cpu.mem_map(0, 0x50000)
        cpu.mem_write(0x20100, game)
        for reg, value in ((UC_X86_REG_CS, 0x2000), (UC_X86_REG_DS, 0x2000),
                           (UC_X86_REG_SS, 0x1000), (UC_X86_REG_SP, 0xff00),
                           (UC_X86_REG_IP, entry)):
            cpu.reg_write(reg, value)
        cpu.mem_write(0x2740f, bytes([3, 0x6e, 0xb8, 4]))
        reached = []

        def hook(machine, address, _size, _data):
            ip = address - 0x20000
            if ip in (0x4bf7, 0xae28):
                sp = machine.reg_read(UC_X86_REG_SP)
                ret = int.from_bytes(machine.mem_read(0x10000 + sp, 2), "little")
                machine.reg_write(UC_X86_REG_SP, (sp + 2) & 0xffff)
                machine.reg_write(UC_X86_REG_IP, ret)
            elif ip in (0xb0c0, 0xb8b3):
                reached.append(ip)
                machine.emu_stop()

        cpu.hook_add(UC_HOOK_CODE, hook)
        cpu.emu_start(0x20000 + entry, 0x50000, count=100)
        assert reached == [destination]
        assert cpu.reg_read(UC_X86_REG_AX) == choice and cpu.reg_read(UC_X86_REG_SP) == 0xff00
        for at, expected in ((0x75ae, b"\x03"), (0x75ac, b"\x6e\xb8"),
                             (0x75a8, b"\x04"), (0xda1e, b"\x07")):
            assert bytes(cpu.mem_read(0x20000 + at, len(expected))) == expected
    print("Both target callbacks restore the hit table and select their continuation")


if __name__ == "__main__":
    main()
