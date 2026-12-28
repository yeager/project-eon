"""Verify Production's mouse release, cursor and unchanged hover on the CPU."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D3,
    UC_M68K_REG_D7, UC_M68K_REG_PC,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    args = parser.parse_args()
    intro = bytes(intro_from_archive(args.disk1))
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, intro)
    cpu.mem_write(0x71100, bytes(range(256)) * 125)
    for address, value, size in (
        (0x17fce, 1, 2), (0x17fd3, 0, 1), (0x17fd4, 1, 1),
        (0x17fd6, 0x18502, 4), (0x17fc2, 20, 2), (0x17fc8, 96, 2),
        (0x2c056, 0x71100, 4), (0x79ffc, 0x1a558, 4), (0x7a000, 0x17230, 4),
    ):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    polls = []

    def release(_cpu, _address, _size, _data):
        polls.append(True)
        if len(polls) == 2:
            cpu.mem_write(0x17fce, bytes(2))

    cpu.hook_add(UC_HOOK_CODE, release, begin=0x16e78, end=0x16e78)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x16e78, 0x17230, count=1_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x17230 and len(polls) == 2
    assert bytes(cpu.mem_read(0x17fd3, 2)) == b"\x01\x00"
    assert bytes(cpu.mem_read(0x18600, 8)) == bytes.fromhex("000a0059000748a0")
    assert hashlib.sha256(bytes(cpu.mem_read(0x183f8, 256))).hexdigest() == (
        "7e9edf466eb3923b16d476912b15351a31c8fece255cb01c729cebfaf7ee7a37")
    assert hashlib.sha256(bytes(cpu.mem_read(0x71100, 32000))).hexdigest() == (
        "8687905caa15c660e98826d0120592279ef3c267129ba7c43e61850ed145212d")

    for address, value, size in (
        (0x1a412, 0x1967e, 4), (0x1a3f6, 13, 4), (0x1a416, 0x197c0, 4),
        (0x1a422, 0, 1), (0x29f12, 0x2a866, 4), (0x298a6, 0, 1),
    ):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1a55e, 0x1a6d8, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1a6d8
    assert cpu.reg_read(UC_M68K_REG_D3) & 0xffff == 13
    assert cpu.reg_read(UC_M68K_REG_D7) & 0xffff == 9
    assert bytes(cpu.mem_read(0x1a402, 2)) == b"\x00\x09"
    assert bytes(cpu.mem_read(0x1a416, 4)) == (0x197c0).to_bytes(4, "big")
    for address, value, size in (
        (0x17fc2, 20, 2), (0x170fa, 320, 2), (0x170f6, 123, 4), (0x1885c, 0, 2),
    ):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x17230, 0x1727c, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1727c
    assert bytes(cpu.mem_read(0x170f6, 6)) == bytes.fromhex("000000000014")
    # A seconds rollover may leave the refresh flag set during the wait.
    # The empty production table clears it without drawing or advancing time.
    for address, value, size in (
        (0x1885c, 1, 2), (0xb7f6, 1, 1), (0x1aea6, 4, 2),
        (0x1bfd0, 0, 1), (0x170f6, 123, 4),
    ):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    screen_before = bytes(cpu.mem_read(0x71100, 32000))
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x17230, 0x1727c, count=10000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1727c
    assert bytes(cpu.mem_read(0x1885c, 2)) == bytes(2)
    assert bytes(cpu.mem_read(0x1bfd0, 1)) == bytes(1)
    assert bytes(cpu.mem_read(0x170f6, 4)) == (123).to_bytes(4, "big")
    assert bytes(cpu.mem_read(0x71100, 32000)) == screen_before
    print("Verified Production mouse release, cursor and stable hover")


if __name__ == "__main__":
    main()
