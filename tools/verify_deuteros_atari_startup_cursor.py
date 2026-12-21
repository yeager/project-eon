#!/usr/bin/env python3
"""Verify the bounded Atari startup cursor save and composition."""
import argparse
import hashlib
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(intro):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    for address, value, size in ((0x16e40, 0x71100, 4), (0x2c056, 0x71100, 4),
                                 (0x79ffc, 0x90000, 4), (0x17fc2, 0x140, 2),
                                 (0x17fc8, 0x60, 2), (0x17fd6, 0x18502, 4)):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    cpu.mem_write(0x71100, bytes([0xa5])*32000)
    cpu.mem_write(0x17fd3, bytes([0, 1]))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.reg_write(UC_M68K_REG_D0, 0x1e)
    cpu.emu_start(0x2cb88, 0x90000, count=5_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    before = b"".join(bytes(cpu.mem_read(0x748f0+r*160, 16)) for r in range(16))
    assert hashlib.sha256(before).hexdigest() == \
        "190d9841fafede2748cac5bc4dd499595507ec76626d8ba21db4fdb73e5e4b1c"
    cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1858e, 0x90000, count=100_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    assert bytes(cpu.mem_read(0x183f8, 256)) == before
    assert bytes(cpu.mem_read(0x17fd3, 2)) == bytes([1, 0])
    after = b"".join(bytes(cpu.mem_read(0x748f0+r*160, 16)) for r in range(16))
    assert hashlib.sha256(after).hexdigest() == \
        "118281c4677c242d39afed79567430270ade7cd8b1f25b09a98306bba8da5459"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(intro_from_archive(parser.parse_args().disk1))
    print("Atari startup cursor source check passed")
