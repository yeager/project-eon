"""Verify the bounded home-order slot search using original x86 instructions."""

import argparse
import hashlib
from zipfile import ZipFile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16
from unicorn.x86_const import (
    UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CS, UC_X86_REG_DS,
    UC_X86_REG_ES, UC_X86_REG_IP, UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_EFLAGS,
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive")
    args = parser.parse_args()
    with ZipFile(args.archive) as archive:
        member = next(n for n in archive.namelist() if n.lower().endswith("/2200ad.exe"))
        game = archive.read(member)
    if len(game) != 54391 or hashlib.sha256(game).hexdigest() != (
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
    ):
        raise SystemExit("English executable identity mismatch")
    for lookup in range(0, 32, 4):
        for free_index in [None, *range(8)]:
            cpu = Uc(UC_ARCH_X86, UC_MODE_16)
            cpu.mem_map(0, 0x100000)
            base = 0x10000
            cpu.mem_write(base + 0x100, game)

            def word(offset, value):
                cpu.mem_write(base + offset, value.to_bytes(2, "little"))

            word(0xda20, 0x4000)
            word(0x40ed, 0)
            word(0x1046, 0x5000)
            word(0x1048, 0x1000)
            word(0x5000, lookup)
            for index in range(8):
                offset = 0x4088 + ((lookup + index * 4) & 0x1c)
                word(offset, 0 if index == free_index else 1)
            for reg in (UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS):
                cpu.reg_write(reg, 0x1000)
            cpu.reg_write(UC_X86_REG_BX, 0x4000)
            cpu.reg_write(UC_X86_REG_SP, 0xf000)
            # Stop at the instruction following CALL, before the branch.
            cpu.emu_start(base + 0xb22b, base + 0xb22e, count=300)
            assert cpu.reg_read(UC_X86_REG_IP) == 0xb22e
            zero = bool(cpu.reg_read(UC_X86_REG_EFLAGS) & 0x40)
            assert zero == (free_index is None)
            if free_index is not None:
                assert cpu.reg_read(UC_X86_REG_BX) == 0x4088 + ((lookup + free_index * 4) & 0x1c)
                assert cpu.reg_read(UC_X86_REG_AX) == ((lookup + free_index * 4) & 0x1c)
    print("Verified 72 home-order slot searches with original x86 code")


if __name__ == "__main__":
    main()
