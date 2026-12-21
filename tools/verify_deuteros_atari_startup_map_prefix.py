#!/usr/bin/env python3
"""Verify the bounded Atari startup map word-to-nibble conversion."""
import argparse
import hashlib
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_PC, UC_M68K_REG_SR
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(intro):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.hook_add(UC_HOOK_CODE, lambda machine, *_: machine.emu_stop(),
                 begin=0x264a6, end=0x264a6)
    cpu.emu_start(0x2648a, 0x90000, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x264a6
    result = bytes(cpu.mem_read(0x14078, 42))
    assert hashlib.sha256(result).hexdigest() == \
        "00a93ad6879b0fcaff1746ccd2c945e9a6f2e9791a7ca2b33e68e7b15c9c3510"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(intro_from_archive(parser.parse_args().disk1))
    print("Atari startup map prefix source check passed")
