#!/usr/bin/env python3
"""Verify the bounded Millennium Amiga sample setup against the source CPU."""

import argparse
import hashlib
from pathlib import Path
from zipfile import ZipFile

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A2, UC_M68K_REG_A4,
    UC_M68K_REG_A5, UC_M68K_REG_A6, UC_M68K_REG_D0, UC_M68K_REG_D7,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(archive: Path):
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd"
    with ZipFile(archive) as source:
        disk = source.read(source.namelist()[0])
    assert hashlib.sha256(disk).hexdigest() == "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c"
    stage = disk[0x6e000:0x92200]
    assert hashlib.sha256(stage).hexdigest() == "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
    for command, mode, rate, busy in ((3, 10, 0x1234, 0), (0x80, 64, 0xffff, 0),
                                       (0x7f, 64, 12, 0xff), (0xff, 1, 0x400, 0)):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_map(0xdff000, 0x1000)
        cpu.mem_write(0x41000, stage)

        def put(address, value, size):
            cpu.mem_write(address, value.to_bytes(size, "big"))

        def get(address, size):
            return int.from_bytes(cpu.mem_read(address, size), "big")

        for address, value, size in (
            (0x499e6, 0x80000, 4), (0x80000, command, 1), (0x499ee, 0x5a, 1),
            (0x49982, mode, 2), (0x49f69, busy, 1), (0x49b4e, 0x82000, 4),
            (0x49b56, 0x20, 2), (0x49b58, rate, 2),
        ):
            put(address, value, size)
        pitch = get(0x49a54 + 0x21 * 2, 2)
        for reg, value in ((UC_M68K_REG_SR, 0x2700), (UC_M68K_REG_A0, 0x499c4),
                           (UC_M68K_REG_A2, 0x80000), (UC_M68K_REG_A4, 0x49f5e),
                           (UC_M68K_REG_A5, 0x49b4e), (UC_M68K_REG_A6, 0xdff010),
                           (UC_M68K_REG_D0, 0x21), (UC_M68K_REG_D7, 1)):
            cpu.reg_write(reg, value)
        cpu.emu_start(0x4967a, 0x496dc, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x496dc
        signed = command if command < 128 else command - 256
        volume = (((signed & 0xffff) * mode) & 0xffff) >> 6
        period = ((pitch * rate) >> 10) & 0xffff
        for address, value, size in ((0x499ea, 0x80001, 4), (0x499ef, 0x5a, 1),
                                      (0x49f5e, 0x82000, 4), (0x49f62, 0x20, 2),
                                      (0x49f66, volume, 2), (0x49f64, period, 2)):
            assert get(address, size) == value, hex(address)
        if not busy:
            for address, value, size in ((0xdff0b0, 0x82000, 4), (0xdff0b4, 0x20, 2),
                                          (0xdff0b8, volume, 2), (0xdff0b6, period, 2)):
                assert get(address, size) == value, hex(address)
        else:
            assert get(0xdff0b0, 4) == 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    verify(parser.parse_args().archive)
    print("Verified four Millennium Amiga sample setup paths")
