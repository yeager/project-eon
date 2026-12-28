#!/usr/bin/env python3
"""Verify the bounded Atari foreground console branches using source code."""
import argparse
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_INTR, UC_HOOK_MEM_WRITE, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_D1,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(intro, first):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    for address, value, size in ((0x17fc2, 320, 2), (0x17fc8, 96, 2),
                                  (0x170fa, 0, 2), (0x13f36, 0, 2), (0x17fbc, 0, 1)):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    keys = iter([first, 0, ord("c"), ord("C")])
    traps, writes = [], []

    def console(machine, number, _data):
        traps.append(number)
        machine.reg_write(UC_M68K_REG_D0, next(keys))
        machine.reg_write(UC_M68K_REG_PC, 0x187ac)

    def record(_machine, _access, address, size, value, _data):
        if not 0x79000 <= address < 0x80000:
            writes.append((address, size, value))

    cpu.hook_add(UC_HOOK_INTR, console)
    cpu.hook_add(UC_HOOK_MEM_WRITE, record)
    cpu.emu_start(0x17236, 0x1722a, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1722a
    expected = [(0x170fa, 2, 320), (0x170f6, 4, 0)]
    if first == ord("C"):
        expected.append((0x13f36, 2, 0x0101))
        assert traps == [33] * 4
        assert cpu.reg_read(UC_M68K_REG_D1) & 0xffff == 0x0f00
    else:
        assert traps == [33]
    assert writes == expected


def verify_repeat(intro):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    for address, value, size in ((0x17fc2, 320, 2), (0x17fc8, 96, 2),
                                  (0x170fa, 320, 2), (0x170f6, 0, 4),
                                  (0x13f36, 0, 2), (0x17fbc, 0, 1),
                                  (0x1a3f6, 0, 4), (0x2a49a, 3, 2)):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    traps, writes = [], []

    def console(machine, number, _data):
        traps.append(number)
        machine.reg_write(UC_M68K_REG_D0, 0)
        machine.reg_write(UC_M68K_REG_PC, 0x187ac)

    def record(_machine, _access, address, size, value, _data):
        if not 0x79000 <= address < 0x80000:
            writes.append((address, size, value))

    def stop_after_three(machine, _address, _size, _data):
        if len(traps) == 3:
            machine.emu_stop()

    cpu.hook_add(UC_HOOK_INTR, console)
    cpu.hook_add(UC_HOOK_MEM_WRITE, record)
    cpu.hook_add(UC_HOOK_CODE, stop_after_three, begin=0x1722a, end=0x1722a)
    cpu.emu_start(0x1722a, 0x90000, count=30000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1722a
    assert traps == [33] * 3
    assert writes == [(0x1a422, 1, 0), (0x18b69, 1, 0),
                      (0x2a498, 2, 1), (0x2a498, 2, 3)] * 3

    # Independently execute the VBL clock branch through its increment.
    writes.clear()
    cpu.mem_write(0x18892, b"\0")
    cpu.emu_start(0x1896a, 0x18978, count=100)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x18978
    assert writes == [(0x170f6, 4, 4)]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    intro = intro_from_archive(parser.parse_args().disk1)
    for key in (0, ord("c"), ord("x"), ord("C")):
        verify(intro, key)
    verify_repeat(intro)
    print("Atari foreground console source checks passed")
