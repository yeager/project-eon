#!/usr/bin/env python3
"""Verify the bounded Atari startup Setpalette request against 68000 source."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(intro):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.reg_write(UC_M68K_REG_D0, 0)
    cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
    cpu.hook_add(UC_HOOK_CODE, lambda machine, *_: machine.emu_stop(),
                 begin=0x2c120, end=0x2c120)
    cpu.emu_start(0x2c0ee, 0x90000, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x2c120
    sp = cpu.reg_read(UC_M68K_REG_A7)
    read = lambda address, size: int.from_bytes(cpu.mem_read(address, size), "big")
    assert read(sp, 2) == 6 and read(sp+2, 4) == 0x1447a
    assert read(0x18884, 1) == 0
    before = intro[0x1447a-0xb000:0x1449a-0xb000]
    table = intro[0x2c05a-0xb000:0x2c060-0xb000]
    expected = before[:10] + table + before[16:]
    actual = bytes(cpu.mem_read(0x1447a, 32))
    assert actual == expected
    assert hashlib.sha256(actual).hexdigest() == \
        "2dc8f663059fdafb783e2b2a32514cf1ff973023491311cca3c6d1d4260f24e5"
    cpu.emu_start(0x2c122, 0x90000, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(intro_from_archive(parser.parse_args().disk1))
    print("Atari startup palette source check passed")
