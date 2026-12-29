#!/usr/bin/env python3
"""Verify the bounded DOS status wrapper after a target order."""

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
    for video in (0, 1):
        for policy in (1, 3):
            cpu = Uc(UC_ARCH_X86, UC_MODE_16)
            cpu.mem_map(0, 0x50000)
            cpu.mem_write(0x20100, game)
            cpu.mem_write(0x20121, bytes((video, policy)))
            cpu.mem_write(0x2d0c7, b"\x02\x00")
            cpu.mem_write(0x1ff00, b"\x00\x90")
            for reg, value in ((UC_X86_REG_CS, 0x2000), (UC_X86_REG_DS, 0x2000),
                    (UC_X86_REG_SS, 0x1000), (UC_X86_REG_SP, 0xff00),
                    (UC_X86_REG_AX, 1), (UC_X86_REG_IP, 0xd104)):
                cpu.reg_write(reg, value)
            calls = []

            def hook(machine, address, _size, _data):
                ip = address - 0x20000
                if ip == 0x9000:
                    machine.emu_stop()
                elif ip in (0x0124, 0xcf8f):
                    calls.append((ip, machine.reg_read(UC_X86_REG_AX)))
                    sp = machine.reg_read(UC_X86_REG_SP)
                    ret = int.from_bytes(machine.mem_read(0x10000 + sp, 2), "little")
                    machine.reg_write(UC_X86_REG_SP, (sp + 2) & 0xffff)
                    machine.reg_write(UC_X86_REG_IP, ret)

            cpu.hook_add(UC_HOOK_CODE, hook)
            cpu.emu_start(0x2d104, 0x50000, count=200)
            assert cpu.reg_read(UC_X86_REG_IP) == 0x9000
            assert cpu.reg_read(UC_X86_REG_SP) == 0xff02
            assert bytes(cpu.mem_read(0x2d0c7, 2)) == b"\x02\x00"
            assert calls == ([(0x0124, 0x13), (0xcf8f, 0x0e)] if not video else [])
    print("Target selector retained across both video and sound policy branches")


if __name__ == "__main__":
    main()
