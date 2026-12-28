#!/usr/bin/env python3
"""Verify the bounded first VBL callback suffix against the 68000 source."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(path):
    intro = intro_from_archive(path)
    suffix = intro[0x18a2c - 0xb000:0x18a5c - 0xb000]
    assert hashlib.sha256(suffix).hexdigest() == (
        "91cd47a217057a9faeacf974467619ae919181bdcec570402ddae9bc56e136f1"
    )
    for flags, counter in ((0, 0x32), (1, 0), (1, 1), (1, 2), (5, 0xffff)):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, bytes(intro))
        cpu.mem_write(0x17fce, flags.to_bytes(2, "big") + counter.to_bytes(2, "big"))
        cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x18a2c, 0x90000, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        if not flags & 1:
            counter = 0x19
        else:
            if not counter:
                flags |= 4
                counter = 1
            counter -= 1
        assert bytes(cpu.mem_read(0x17fce, 4)) == (
            flags.to_bytes(2, "big") + counter.to_bytes(2, "big")
        )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(parser.parse_args().disk1)
    print("Atari startup VBL return source check passed")
