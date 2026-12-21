#!/usr/bin/env python3
"""Check the bounded startup entry against the original 68000 instructions."""
import argparse

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0,
    UC_M68K_REG_D1, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(intro):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
    cpu.emu_start(0x27ae4, 0x27aec, count=10)
    assert int.from_bytes(cpu.mem_read(0x25dc, 4), "big") == 0xc8000
    cpu.hook_add(UC_HOOK_CODE, lambda machine, *_: machine.emu_stop(),
                 begin=0x171be, end=0x171be)
    cpu.emu_start(0x171a2, 0x90000, count=20)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x171be
    assert cpu.reg_read(UC_M68K_REG_D0) == 0xc004d
    assert cpu.reg_read(UC_M68K_REG_D1) == 0x80000
    assert int.from_bytes(cpu.mem_read(0x1e89a, 4), "big") == 0x80000


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(intro_from_archive(parser.parse_args().disk1))
    print("Atari startup entry source check passed")
