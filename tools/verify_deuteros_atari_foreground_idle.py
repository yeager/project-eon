#!/usr/bin/env python3
"""Verify the bounded first idle foreground poll using source 68000 code."""
import argparse
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE, UC_HOOK_INTR
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(path):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro_from_archive(path)))
    for address, value, size in ((0x17fc2, 320, 2), (0x17fc8, 96, 2),
                                  (0x170fa, 0, 2), (0x13f36, 0, 1), (0x17fbc, 0, 1)):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    writes, traps = [], []
    def record(_cpu, _access, address, size, value, _data):
        if not 0x79000 <= address < 0x80000:
            writes.append((address, size, value))
    def console_no_key(machine, number, _data):
        traps.append(number)
        machine.reg_write(UC_M68K_REG_D0, 0)
        machine.reg_write(UC_M68K_REG_PC, 0x187ac)
    cpu.hook_add(UC_HOOK_MEM_WRITE, record)
    cpu.hook_add(UC_HOOK_INTR, console_no_key)
    cpu.emu_start(0x17236, 0x1722a, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1722a
    assert writes == [(0x170fa, 2, 320), (0x170f6, 4, 0)]
    assert traps == [33]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(parser.parse_args().disk1)
    print("Atari first idle foreground source check passed")
