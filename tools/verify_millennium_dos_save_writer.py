#!/usr/bin/env python3
"""Check the bounded English DOS save writer against original x86 execution."""

import argparse
import hashlib
from pathlib import Path
from zipfile import ZipFile, is_zipfile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_CS, UC_X86_REG_CX,
    UC_X86_REG_DS, UC_X86_REG_DX, UC_X86_REG_EFLAGS, UC_X86_REG_ES,
    UC_X86_REG_IP, UC_X86_REG_SP, UC_X86_REG_SS)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="original ZIP or 2200AD.EXE")
    path = parser.parse_args().game
    if is_zipfile(path):
        with ZipFile(path) as archive:
            entries = [e for e in archive.infolist() if e.filename.lower().endswith("/2200ad.exe")]
            if len(entries) != 1 or entries[0].file_size != 54391:
                raise SystemExit("Expected one bounded English executable")
            game = archive.read(entries[0])
    else:
        with path.open("rb") as executable:
            game = executable.read(54392)
    if len(game) != 54391 or hashlib.sha256(game).hexdigest() != (
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"):
        raise SystemExit("English executable identity mismatch")

    cpu = Uc(UC_ARCH_X86, UC_MODE_16)
    cpu.mem_map(0, 0x100000)
    base = 0x30000
    value = lambda at: (at * 37 + 11) & 255
    memory = bytearray(value(at) for at in range(0x10000))
    for start, end in ((0xc675, 0xc6d5), (0xc6ea, 0xc7e5)):
        memory[start:end] = game[start-0x100:end-0x100]
    memory[0x2fb0:0x2fb2] = bytes((0x56, 0))
    memory[0x112:0x116] = bytes((0, 0, 0, 0x40))
    cpu.mem_write(base, bytes(memory))
    cpu.mem_write(0x40000, bytes(value(at) for at in range(0xa50)))
    for reg in (UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS):
        cpu.reg_write(reg, 0x3000)
    cpu.reg_write(UC_X86_REG_SP, 0xff00)
    cpu.reg_write(UC_X86_REG_EFLAGS, 2)
    stream = bytearray()

    def intercept(machine, address, size, _):
        if address == base + 0xc675:
            ds = machine.reg_read(UC_X86_REG_DS)
            dx = machine.reg_read(UC_X86_REG_DX)
            cx = machine.reg_read(UC_X86_REG_CX)
            stream.extend(machine.mem_read((ds << 4) + dx, cx))
            sp = machine.reg_read(UC_X86_REG_SP)
            ret = int.from_bytes(machine.mem_read(base + sp, 2), "little")
            machine.reg_write(UC_X86_REG_SP, (sp + 2) & 0xffff)
            machine.reg_write(UC_X86_REG_AX, cx)
            machine.reg_write(UC_X86_REG_DS, 0x3000)
            machine.reg_write(UC_X86_REG_IP, ret)

    cpu.hook_add(UC_HOOK_CODE, intercept)
    cpu.emu_start(base + 0xc6ea, base + 0xc7e1, count=20000)
    assert cpu.reg_read(UC_X86_REG_IP) == 0xc7e1
    assert len(stream) == 0x2542
    assert stream[:2] == bytes((0x56, 0))
    digest = hashlib.sha256(stream).hexdigest()
    assert digest == "53e341bf8695641bc13fbde358f2807dec72a2f3990a6c257b7754ce89f3e0ea"
    print("Verified original save-writer stream:", digest)


if __name__ == "__main__":
    main()
