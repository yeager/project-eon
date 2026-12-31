#!/usr/bin/env python3
"""Verify the bounded Atari Teams grid hit test using the original 68000 code."""

import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_D3,
    UC_M68K_REG_D4, UC_M68K_REG_PC,
)

from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    intro = bytes(intro_from_archive(parser.parse_args().disk1))
    for address, size, digest in (
        (0x21814, 0x38, "268589cbf6e8dd3e1fdf2b064d832e6a9f5166b6976146f4479c3cbdb33dd773"),
        (0x197f6, 0x1a, "bfbdaf96e19e0c9e0fa936ffec431f6311392b62190d8a2d6b4a62456d49b353"),
        (0x1a97c, 0x3e, "c3c04a8f6961bb1898d445010b559bd3820a4357a7f029d6ab6c1d7c383e64ff"),
    ):
        start = address - 0xb000
        assert hashlib.sha256(intro[start:start + size]).hexdigest() == digest
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, intro)

    def write(address, value, size):
        cpu.mem_write(address, value.to_bytes(size, "big"))

    def read(address, size):
        return int.from_bytes(cpu.mem_read(address, size), "big")

    write(0x11d2c, 0x11e0a, 4)
    for index, entry, flags, expected in (
        (0, 1, 0x41, 174), (0, 0, 0x41, 129),
        (1, 2, 0x01, 130), (1, 2, 0x80, 174),
    ):
        write(0x11e0a + index * 2, entry, 2)
        if entry:
            write(0x117c2 + (entry - 1) * 8, flags, 1)
        write(0x79ffc, 0x90000, 4)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.reg_write(UC_M68K_REG_D0, index)
        cpu.emu_start(0x1a97c, 0x90000, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        assert cpu.reg_read(UC_M68K_REG_D0) & 0xffff == expected
        assert read(0x1a404, 2) == index + 1
    address = 0x21a3e
    assert hashlib.sha256(intro[address-0xb000:address-0xb000+0x12a]).hexdigest() == (
        "21b12a2c1e60580e5dc64a347e82484828c6a8c9126031a74b79cafee2d334ff")
    for location, value, size in (
        (0x1a404, 1, 2), (0x11d28, 0x11e04, 4), (0x11d1e, 0x11dc6, 4),
        (0x11e04, 0, 2), (0x11dc6, 0, 2), (0x11e0a, 1, 2),
        (0x117c2, 0x41, 1), (0x117c5, 4, 1), (0x117c8, 3, 2),
        (0x14374, 0, 2),
    ):
        write(location, value, size)
    reached = []

    def return_service(machine, at, _size, _data):
        if at == 0x2186c:
            reached.append(at)
            machine.emu_stop()
        else:
            sp = machine.reg_read(UC_M68K_REG_A7)
            target = int.from_bytes(machine.mem_read(sp, 4), "big")
            machine.reg_write(UC_M68K_REG_A7, sp+4)
            machine.reg_write(UC_M68K_REG_PC, target)

    cpu.hook_add(UC_HOOK_CODE, return_service, begin=0x2186c, end=0x2186c)
    cpu.hook_add(UC_HOOK_CODE, return_service, begin=0x2833e, end=0x2833e)
    cpu.emu_start(0x21a3e, 0x90000, count=1000)
    assert reached and (read(0x11dc6, 2), read(0x11e0a, 2),
                        read(0x117c8, 2), read(0x117c5, 1)) == (1, 0, 3, 4)
    # The Teams panel's dynamic bay rectangle has four 28-line rows.
    # Stop before the hover sound and text services.
    def stop_hover(machine, *_):
        machine.emu_stop()

    cpu.hook_add(UC_HOOK_CODE, stop_hover, begin=0x1a5f6, end=0x1a5f6)
    write(0x1a416, 0x197f6, 4)
    write(0x11d2c, 0x11e0a, 4)
    write(0x117c2, 0x41, 1)
    for row in range(4):
        for occupied in (False, True):
            write(0x11e0a + row * 2, int(occupied), 2)
            for y in (60 + row * 28, min(166, 87 + row * 28)):
                write(0x1a3f6, 0, 4)
                write(0x79ffc, 0x90000, 4)
                cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
                cpu.reg_write(UC_M68K_REG_D3, 160)
                cpu.reg_write(UC_M68K_REG_D4, y)
                cpu.emu_start(0x1a740, 0x90000, count=1000)
                assert cpu.reg_read(UC_M68K_REG_PC) == 0x1a5f6
                assert read(0x1a404, 2) == row + 1
                assert read(0x1a402, 2) == 54
                assert read(0x1a3f6, 4) == (174 if occupied else 129)
            write(0x11e0a + row * 2, 0, 2)
    # The Teams loop shares the foreground time button hit test.
    # Skip the sound service and stop before the text service.
    def skip_sound(machine, *_):
        sp = machine.reg_read(UC_M68K_REG_A7)
        target = int.from_bytes(machine.mem_read(sp, 4), "big")
        machine.reg_write(UC_M68K_REG_A7, sp + 4)
        machine.reg_write(UC_M68K_REG_PC, target)

    cpu.hook_add(UC_HOOK_CODE, skip_sound, begin=0x29fe2, end=0x29fe2)
    for location, value, size in (
        (0x1a416, 0x197f6, 4), (0x17fce, 0, 2), (0x17fc2, 0, 2),
        (0x17fc8, 16, 2), (0x1a3f6, 0, 4), (0x2a49a, 3, 2),
        (0x17fd3, 1, 1), (0x79ffc, 0x90000, 4),
    ):
        write(location, value, size)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1a424, 0x1a5f6, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1a5f6
    assert (read(0x1a3f6, 4), read(0x1a404, 2), read(0x1a402, 2),
            read(0x2a498, 2)) == (26, 0, 1, 4)
    print("Atari Teams source grid checks passed")


if __name__ == "__main__":
    main()
