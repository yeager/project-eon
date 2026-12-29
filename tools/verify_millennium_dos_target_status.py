#!/usr/bin/env python3
"""Verify the bounded status/value branch using the original x86 instructions."""
import argparse
import hashlib
from pathlib import Path
from zipfile import ZipFile, is_zipfile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_CX, UC_X86_REG_DX, UC_X86_REG_SI,
    UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_SS, UC_X86_REG_SP, UC_X86_REG_IP)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    path = parser.parse_args().game
    if is_zipfile(path):
        with ZipFile(path) as archive:
            entries = [entry for entry in archive.infolist()
                       if entry.filename.lower().endswith("/2200ad.exe")]
            if len(entries) != 1 or entries[0].file_size != 54391:
                raise SystemExit("Expected one bounded English executable")
            game = archive.read(entries[0])
    else:
        with path.open("rb") as stream:
            game = stream.read(54392)
    if hashlib.sha256(game).hexdigest() != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57":
        raise SystemExit("English executable identity mismatch")
    assert game[0x8ae7:0x8aea] == b"PRB"
    for kind in (1, 6):
        cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        cpu.mem_map(0, 0x80000)
        cs, pool = 0x20000, 0x40000
        cpu.mem_write(cs + 0x100, game)
        cpu.mem_write(pool + 4, bytes([kind]))
        cpu.mem_write(pool + 4 + 0x10, bytes.fromhex("00132d00"))
        for reg, value in ((UC_X86_REG_CS, 0x2000), (UC_X86_REG_DS, 0x4000),
                           (UC_X86_REG_SS, 0x6000), (UC_X86_REG_SP, 0xff00),
                           (UC_X86_REG_SI, 4), (UC_X86_REG_CX, 0x0309),
                           (UC_X86_REG_IP, 0xaf0e)):
            cpu.reg_write(reg, value)
        def hook(machine, address, _size, _data):
            if address == cs + 0xaf28:
                machine.emu_stop()
        cpu.hook_add(UC_HOOK_CODE, hook)
        cpu.emu_start(cs + 0xaf0e, 0x80000, count=32)
        assert cpu.reg_read(UC_X86_REG_IP) == 0xaf28
        assert cpu.reg_read(UC_X86_REG_SI) == 0x14
        assert cpu.reg_read(UC_X86_REG_DX) == 0x40
    print("Both object types reach the nonzero date branch")


if __name__ == "__main__":
    main()
