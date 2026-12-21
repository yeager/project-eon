#!/usr/bin/env python3
"""Verify the bounded first $18cfe sprite pass against 68000 source."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(intro):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    for address, value in ((0xb01a, 0xb008), (0x2c056, 0x71100), (0x79ffc, 0x90000)):
        cpu.mem_write(address, value.to_bytes(4, "big"))
    cpu.mem_write(0x71100, bytes([0xa5]) * 32000)
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    touched = set()

    def record(_cpu, _access, address, size, _value, _data):
        if 0x71100 <= address < 0x78e00:
            touched.update(range(address, address + size))

    cpu.hook_add(UC_HOOK_MEM_WRITE, record)
    cpu.emu_start(0x18cfe, 0x90000, count=2_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    expected = set()
    for start in (0x71b00, 0x71b09, 0x72500, 0x72509, 0x72f00, 0x72f09, 0x73900, 0x73909):
        for row in range(16):
            address = start + row * 160
            for _ in range(3):
                expected.update(address + plane * 2 for plane in range(4))
                address += 1
                if not address & 1:
                    address += 6
    assert touched == expected and len(touched) == 1536
    pixels = bytes(cpu.mem_read(address, 1)[0] for address in sorted(touched))
    assert hashlib.sha256(pixels).hexdigest() == \
        "45ba187fe0c6fc7239b7994aad486a1e667167ad44a94d40c6e36a64504037bf"
    assert bytes(cpu.mem_read(0x71100, 1)) == b"\xa5"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(intro_from_archive(parser.parse_args().disk1))
    print("Atari startup sprite source check passed")
