#!/usr/bin/env python3
"""Verify the bounded target handoff with controlled type-one and type-six objects."""
import argparse
import hashlib
from pathlib import Path
from zipfile import ZipFile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_CX, UC_X86_REG_SI,
    UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS, UC_X86_REG_SP, UC_X86_REG_IP)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    with ZipFile(parser.parse_args().archive) as archive:
        entries = [e for e in archive.infolist() if e.filename.lower().endswith("/2200ad.exe")]
        if len(entries) != 1 or entries[0].file_size != 54391:
            raise SystemExit("Expected one bounded English executable")
        game = archive.read(entries[0])
    if hashlib.sha256(game).hexdigest() != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57":
        raise SystemExit("English executable identity mismatch")
    for kind in (1, 6):
        cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        cpu.mem_map(0, 0x80000)
        cs, pool, ss = 0x20000, 0x40000, 0x60000
        cpu.mem_write(cs + 0x100, game)
        cpu.mem_write(cs + 0x112, b"\x04\x00\x00\x40")
        cpu.mem_write(cs + 0xada6, b"\x15\x00\x00\x13\x2d\x00")
        cpu.mem_write(cs + 0xda2a, b"\x04\x00")
        cpu.mem_write(pool + 4, bytes([kind]))
        cpu.mem_write(pool + 4 + 0x0e, b"\x0a")
        for reg, value in ((UC_X86_REG_CS, 0x2000), (UC_X86_REG_DS, 0x2000),
                           (UC_X86_REG_ES, 0x2000), (UC_X86_REG_SS, 0x6000),
                           (UC_X86_REG_SP, 0xff00), (UC_X86_REG_IP, 0xb0c0)):
            cpu.reg_write(reg, value)
        seen = []

        def hook(machine, address, _size, _data):
            ip = address - cs
            if ip == 0x0666:
                ax = machine.reg_read(UC_X86_REG_AX)
                seen.append(ax)
                sp = machine.reg_read(UC_X86_REG_SP)
                ret = int.from_bytes(machine.mem_read(ss + sp, 2), "little")
                machine.reg_write(UC_X86_REG_SP, (sp + 2) & 0xffff)
                machine.reg_write(UC_X86_REG_IP, ret)
            elif ip == 0x05c2:
                seen.append(machine.reg_read(UC_X86_REG_AX))
                machine.emu_stop()

        cpu.hook_add(UC_HOOK_CODE, hook)
        cpu.emu_start(cs + 0xb0c0, 0x80000, count=200)
        assert seen == [0x3b, kind + 0x41, kind + 0x41]
        assert cpu.reg_read(UC_X86_REG_CX) == (0x0300 | 0x15)
        assert cpu.reg_read(UC_X86_REG_SI) == 4
        assert bytes(cpu.mem_read(pool + 4 + 0x10, 4)) == b"\x00\x13\x2d\x00"
        assert bytes(cpu.mem_read(pool + 4 + 0x1a, 2)) == b"\x03\x00"
    print("Both target order types reach the inline stream")


if __name__ == "__main__":
    main()
