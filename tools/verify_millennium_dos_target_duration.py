#!/usr/bin/env python3
"""Verify target-preview duration branches with the original English x86."""

import argparse
import hashlib
from pathlib import Path
from zipfile import ZipFile, is_zipfile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_CS, UC_X86_REG_DS,
    UC_X86_REG_ES, UC_X86_REG_EFLAGS, UC_X86_REG_IP, UC_X86_REG_SP, UC_X86_REG_SS)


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

    for distance in (0, 1, 23, 24, 25, 8759, 8760, 8761, 17520, 65535):
        cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        cpu.mem_map(0, 0x100000)
        base = 0x30000
        cpu.mem_write(base + 0x100, game)
        cpu.mem_write(base + 0xada4, distance.to_bytes(2, "little"))
        for reg in (UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS):
            cpu.reg_write(reg, 0x3000)
        cpu.reg_write(UC_X86_REG_SP, 0xff00)
        cpu.reg_write(UC_X86_REG_EFLAGS, 2)
        calls = []

        def intercept(machine, address, _size, _data):
            if address not in (base + 0x700, base + 0x6f6, base + 0x5c2):
                return
            sp = machine.reg_read(UC_X86_REG_SP)
            ret = int.from_bytes(machine.mem_read(base + sp, 2), "little")
            if address == base + 0x5c2:
                # The inline-text service advances its return address past NUL.
                for _ in range(32):
                    char = machine.mem_read(base + ret, 1)[0]
                    ret += 1
                    if not char:
                        break
                else:
                    raise AssertionError("Unterminated inline unit")
            else:
                calls.append((address - base, machine.reg_read(UC_X86_REG_AX)))
            machine.reg_write(UC_X86_REG_SP, (sp + 2) & 0xffff)
            machine.reg_write(UC_X86_REG_IP, ret)

        cpu.hook_add(UC_HOOK_CODE, intercept)
        cpu.emu_start(base + 0xb7e3, base + 0xb835, count=2000)
        assert cpu.reg_read(UC_X86_REG_IP) == 0xb835
        days, hours = divmod(distance, 24)
        years, days = divmod(days, 365)
        expected = []
        if years:
            expected.append((0x700, years))
        # A nonzero year count enters the days printer unconditionally and
        # clears BX, which otherwise holds the hour remainder.
        if years or days:
            expected.append((0x6f6, days))
        if hours and not years:
            expected.append((0x700, hours))
        assert calls == expected, (distance, calls, expected)
    print("Verified ten original target-preview duration branches")


if __name__ == "__main__":
    main()
