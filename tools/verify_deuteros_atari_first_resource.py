#!/usr/bin/env python3
"""Verify the bounded first resource against its 68000 source."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A4, UC_M68K_REG_A7,
    UC_M68K_REG_D0, UC_M68K_REG_D1, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(intro):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    cpu.mem_write(0x16e40, (0x71100).to_bytes(4, "big"))
    cpu.mem_write(0x71100, bytes([0xa5]) * 32000)
    cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.reg_write(UC_M68K_REG_D0, 0xc004d)
    cpu.reg_write(UC_M68K_REG_D1, 0x80000)
    touched = set()

    def record(_cpu, _access, address, size, _value, _data):
        if 0x71100 <= address < 0x78e00:
            touched.update(range(address, address + size))

    cpu.hook_add(UC_HOOK_MEM_WRITE, record)
    cpu.emu_start(0x2cb88, 0x90000, count=2_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    assert cpu.reg_read(UC_M68K_REG_A4) == 0x63c3b
    addresses = [
        0x78418 + plane*2 + row*160 + col*8 + byte
        for plane in range(4) for row in range(16)
        for col in range(17) for byte in range(2)
    ]
    assert touched == set(addresses)
    packed = bytes(cpu.mem_read(address, 1)[0] for address in addresses)
    assert hashlib.sha256(packed).hexdigest() == \
        "500c618cbe15f3b4e15461b77221cde4b924b4184b4ae5a229481286a5901dfe"
    assert bytes(cpu.mem_read(0x71100, 1)) == b"\xa5"
    assert bytes(cpu.mem_read(0x2c046, 8)) == bytes.fromhex("0044801000110010")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(intro_from_archive(parser.parse_args().disk1))
    print("Atari first resource source check passed")
