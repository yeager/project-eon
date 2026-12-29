#!/usr/bin/env python3
"""Cross-check the bounded English DOS save loader against original x86."""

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

    expected = (
        "525d357ff3e0f0c806921326c38ddf1b37a8dd8774cc1930b9615b41be1a781f",
        "429f9a32e06cd1f326ac60fc4b545d4b846bb2720b3912c1d3e6257b6248788c",
        "4a849abad379e04f9b74e978005fcb7222fcf2e3ddca5353fec5e092ed5aa54b",
        "245cfa46a0d61703520379db444315893df3ebb09e29091776e3e214f0f326b9",
    )
    indexed = (
        "3b8f24c0cfa19ef552c8362bd7a455864fc80bd3c78bbc4fc2c82c179ee586cf",
        "9c750180a6e361bba45b507d091917bfa70535105b384313e1a118b8305d233b",
        "5c8dba4c675b9a202aeaeeab5bcf38c7500998957f7897de37882b43fe23d11e",
        "3206e51fdd6f5f9e5fb380be630a1fcfa15873bd60f0e07dc57898d1ab36a5d0",
    )
    for flags, digest, indexed_digest in zip((0, 4, 0x40, 0x44), expected, indexed):
        cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        cpu.mem_map(0, 0x100000)
        base, far = 0x30000, 0x50000
        cpu.mem_write(base + 0x100, game)
        cpu.mem_write(base + 0x112, bytes((0x20, 0, 0, 0x50)))
        cpu.mem_write(base + 0x2fb0, bytes((0x56, 0)))
        cpu.mem_write(base + 0xda00, bytes((7,)) + bytes(0x153))
        save = bytearray((i * 37 + 11) & 255 for i in range(0x2542))
        save[0:2] = bytes((0x56, 0))
        save[0x43] = flags
        for reg in (UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS):
            cpu.reg_write(reg, 0x3000)
        cpu.reg_write(UC_X86_REG_SP, 0xff00)
        cpu.reg_write(UC_X86_REG_EFLAGS, 2)
        cursor = 2

        def intercept(machine, address, size, _):
            nonlocal cursor
            if address not in (base + 0xc685, base + 0x596):
                return
            cx = machine.reg_read(UC_X86_REG_CX)
            if address == base + 0xc685:
                ds, dx = machine.reg_read(UC_X86_REG_DS), machine.reg_read(UC_X86_REG_DX)
                assert cursor + cx <= len(save)
                machine.mem_write((ds << 4) + dx, bytes(save[cursor:cursor + cx]))
                cursor += cx
            sp = machine.reg_read(UC_X86_REG_SP)
            ret = int.from_bytes(machine.mem_read(base + sp, 2), "little")
            machine.reg_write(UC_X86_REG_SP, (sp + 2) & 0xffff)
            machine.reg_write(UC_X86_REG_AX, cx if address == base + 0xc685 else 7)
            machine.reg_write(UC_X86_REG_DS, 0x3000)
            machine.reg_write(UC_X86_REG_IP, ret)

        cpu.hook_add(UC_HOOK_CODE, intercept)
        cpu.emu_start(base + 0xc814, base + 0xc955, count=20000)
        assert cpu.reg_read(UC_X86_REG_IP) == 0xc955 and cursor == len(save)
        state = bytes(cpu.mem_read(base + 0x100, len(game)))
        state += bytes(cpu.mem_read(base + 0xda00, 0x154))
        state += bytes(cpu.mem_read(far + 0x20, 0xa50))
        actual = hashlib.sha256(state).hexdigest()
        assert actual == digest
        print(f"Verified original loader flags {flags:02x}: {actual}")
        # The file-panel callback supplies $c974 as the return address for
        # the $9cdd index rebuild. Stop before the cursor service at $c979.
        sp = cpu.reg_read(UC_X86_REG_SP) - 2
        cpu.mem_write(base + sp, bytes((0x74, 0xc9)))
        cpu.reg_write(UC_X86_REG_SP, sp)
        cpu.emu_start(base + 0xc955, base + 0xc979, count=2000)
        assert cpu.reg_read(UC_X86_REG_IP) == 0xc979
        state = bytes(cpu.mem_read(base + 0x100, len(game)))
        state += bytes(cpu.mem_read(base + 0xda00, 0x154))
        state += bytes(cpu.mem_read(far + 0x20, 0xa50))
        assert hashlib.sha256(state).hexdigest() == indexed_digest
        print(f"Verified original loader and index rebuild, flags {flags:02x}")


if __name__ == "__main__":
    main()
