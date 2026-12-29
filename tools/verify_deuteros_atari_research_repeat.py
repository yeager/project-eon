#!/usr/bin/env python3
"""Verify the initial Research training queue with the original 68000 code."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A5,
    UC_M68K_REG_A7, UC_M68K_REG_PC,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    intro = bytes(intro_from_archive(parser.parse_args().disk1))
    for address, size, digest in (
        (0x1b13a, 0x104, "81ab61c2dd1aa51a236457baedfcc0a07a7b240c24b39e076bd6918abc6942e6"),
        (0x1c4ae, 0x56, "5e62228d9cba46a0210d7cf941e07c176a484f73e6e8a49abe28e80d4d1406e7"),
        (0x1c46a, 0x40, "2c6df52186fef0abbda2b015d1ec75a2b42c99947cc37fe5011798369095211c"),
    ):
        start = address - 0xb000
        assert hashlib.sha256(intro[start:start+size]).hexdigest() == digest
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, intro)

    def put(address, value, size):
        cpu.mem_write(address, value.to_bytes(size, "big"))

    def get(address, size):
        return int.from_bytes(cpu.mem_read(address, size), "big")

    def skip_redraw(machine, _address, _size, _data):
        sp = machine.reg_read(UC_M68K_REG_A7)
        target = int.from_bytes(machine.mem_read(sp, 4), "big")
        machine.reg_write(UC_M68K_REG_A7, sp+4)
        machine.reg_write(UC_M68K_REG_PC, target)

    cpu.hook_add(UC_HOOK_CODE, skip_redraw, begin=0x1c3a4, end=0x1c3a4)
    put(0x11d54, 6000, 4)
    put(0x11d5e, 0, 2)
    put(0x11d68, 0, 2)
    put(0x17fce, 0, 2)
    # $1c3e6 computes the Research capacity when Training opens.
    put(0x1c340, 41, 2)
    put(0x11e0a, 0, 8)
    put(0x117c2, 0, 8)
    put(0xb7f7, 0, 1)
    put(0xb80e, 0, 2)
    for address, expected in ((0x1c4ae, (5999, 1)), (0x1c4ae, (5998, 2)),
                              (0x1c46a, (5999, 1))):
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        put(0x79ffc, 0x90000, 4)
        cpu.emu_start(address, 0x90000, count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        assert (get(0x11d54, 4), get(0x11d5e, 2)) == expected, (
            hex(address), get(0x11d54, 4), get(0x11d5e, 2), expected)
    for step in range(1, 26):
        cpu.reg_write(UC_M68K_REG_A0, 0x11d58)
        cpu.reg_write(UC_M68K_REG_A5, 0x1e685)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x1b132, 0x1b23e, count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x1b23e
        if step == 1:
            assert (get(0x11d68, 2), get(0x1e686, 1)) == (23, 1)
        if step == 24:
            assert (get(0x11d5e, 2), get(0x11d68, 2), get(0x1e686, 1)) == (0, 0, 3)
            assert bytes(cpu.mem_read(0x117c2, 8)) == bytes.fromhex("0101000a00000002")
            assert get(0x11e0a, 2) == 1
        if step == 25:
            assert get(0x1e686, 1) == 0
    # A new trainee joins the existing Research team at the next completion.
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    put(0x79ffc, 0x90000, 4)
    cpu.emu_start(0x1c4ae, 0x90000, count=100000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    assert (get(0x11d54, 4), get(0x11d5e, 2)) == (5998, 1)
    for step in range(1, 26):
        cpu.reg_write(UC_M68K_REG_A0, 0x11d58)
        cpu.reg_write(UC_M68K_REG_A5, 0x1e685)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x1b132, 0x1b23e, count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x1b23e
        if step == 24:
            assert (get(0x11d5e, 2), get(0x11d68, 2), get(0x1e686, 1)) == (0, 0, 3)
            assert bytes(cpu.mem_read(0x117c2, 8)) == bytes.fromhex("0101010a00000002")
            assert get(0x11e0a, 2) == 1
        if step == 25:
            assert get(0x1e686, 1) == 0
    print("Verified initial and repeated Research training and cancellation")


if __name__ == "__main__":
    main()
