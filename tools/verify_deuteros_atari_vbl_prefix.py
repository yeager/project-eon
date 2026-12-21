#!/usr/bin/env python3
"""Independent bounded 68000 VBL-prefix check. Requires Python unicorn."""
import argparse
import hashlib
import zipfile

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D1,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def intro_from_archive(path):
    with zipfile.ZipFile(path) as archive:
        disk = archive.read(archive.namelist()[0])
    assert digest(disk) == "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
    intro = bytearray()
    for track in range(0x55800 // 0x1200, (0x55800 + 0x5e600 + 0x11ff) // 0x1200):
        offset = ((track % 80) * 2 + track // 80) * 0x1200
        intro.extend(disk[offset:offset + 0x1200])
    intro = intro[0x55800 % 0x1200:][:0x5e600]
    assert digest(intro) == "9e46e07edcfd2c2058fc44bfc949a1e98f584919ebad29942f3f28d1bd1f542b"
    return intro


def verify(intro, countdown, clock, counter, palette_counter):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_map(0xff0000, 0x10000)
    cpu.mem_write(0xb000, bytes(intro))

    def write(address, value, size):
        cpu.mem_write(address, value.to_bytes(size, "big"))

    def read(address, size):
        return int.from_bytes(cpu.mem_read(address, size), "big")

    write(0x456, 0x800, 4)
    write(0x4ba, 0x12345678, 4)
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    write(0x79ffc, 0x90000, 4)
    cpu.emu_start(0x18a5c, 0x90000, count=1000)
    assert read(0x800, 4) == 0x18898
    assert read(0x18844, 4) == 0x12345678 and read(0x484, 1) == 0xfa
    write(0x18860, countdown, 2)
    write(0x18850, clock, 4)
    write(0x18896, counter, 1)
    write(0x18862, palette_counter, 2)
    cpu.hook_add(UC_HOOK_CODE, lambda machine, *_: machine.emu_stop(),
                 begin=0x188f4, end=0x188f4)
    cpu.emu_start(0x18898, 0x90000, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x188f4
    low = ((countdown & 255) - 1) & 255
    expected = ((countdown & 0xff00) | low) if low else ((countdown & 0xff00) | (countdown >> 8))
    assert read(0x18860, 2) == expected
    assert cpu.reg_read(UC_M68K_REG_D1) & 65535 == expected
    assert read(0x18850, 4) == (clock + 4) & 0xffffffff
    assert read(0x18896, 1) == (counter + 1) & 255
    assert read(0x18862, 2) == ((palette_counter + 1) & 65535 if not low else palette_counter)
    if not low:
        bank = read(0x18884, 1)
        address = 0x18864 + bank * 8 + (((palette_counter + 1) & 3) * 2)
        assert read(0xff825c, 2) == read(address, 2)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    intro = intro_from_archive(parser.parse_args().disk1)
    for case in ((0x505, 0, 0, 0), (0x501, 0xfffffffe, 255, 65535), (0, 12, 4, 0)):
        verify(intro, *case)
    print("Atari VBL source-prefix checks passed")
