#!/usr/bin/env python3
"""Check the original DOS loader's interleaved destination stride."""

import argparse
import hashlib
from pathlib import Path
from zipfile import ZipFile, is_zipfile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16
from unicorn.x86_const import (
    UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_EFLAGS,
    UC_X86_REG_SI, UC_X86_REG_DI,
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="original ZIP or 2200AD.EXE")
    path = parser.parse_args().game
    if is_zipfile(path):
        with ZipFile(path) as archive:
            members = [entry for entry in archive.infolist()
                       if entry.filename.lower().endswith("/2200ad.exe")]
            if len(members) != 1 or members[0].file_size != 54391:
                raise SystemExit("Expected one bounded English executable")
            game = archive.read(members[0])
    else:
        with path.open("rb") as executable:
            game = executable.read(54392)
    if len(game) != 54391 or hashlib.sha256(game).hexdigest() != (
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"):
        raise SystemExit("English executable identity mismatch")

    cpu = Uc(UC_ARCH_X86, UC_MODE_16)
    cpu.mem_map(0, 0x100000)
    base = 0x10000
    cpu.mem_write(base + 0x100, game)
    for reg in (UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES):
        cpu.reg_write(reg, 0x1000)
    cpu.reg_write(UC_X86_REG_EFLAGS, 2)
    # Distinct owned test words expose both discarded and stored halves.
    source = bytes(range(20))
    untouched = bytes([0xa5]) * 24
    cpu.mem_write(base + 0xc56c, source)
    cpu.mem_write(base + 0x27fe, untouched)
    cpu.emu_start(base + 0xc85b, base + 0xc86c, count=100)
    expected = bytearray(untouched)
    for i in range(5):
        expected[4*i:4*i+2] = source[4*i+2:4*i+4]
    assert bytes(cpu.mem_read(base + 0x27fe, 24)) == expected
    assert cpu.reg_read(UC_X86_REG_SI) == 0xc580
    assert cpu.reg_read(UC_X86_REG_DI) == 0x2810
    print("Verified original save-loader interleaving and untouched live pointer")


if __name__ == "__main__":
    main()
