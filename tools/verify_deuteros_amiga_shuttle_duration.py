#!/usr/bin/env python3
"""Verify the bounded kind-one Shuttle duration path against the original CPU code."""
import argparse
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A4, UC_M68K_REG_A7,
    UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(adf):
    for duration, aggregate, expected in (
        (0, 0, b"0000 000.00"), (1, 0, b"0000 001.00"), (65535, 0, b"0065 535.00"),
        (7, 123456, b"0001 241.56"), (0, 123456, b"0001 234.56"),
    ):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0, adf[0x5b000:])
        for at, value, size in (
            (0x1f168, 0x90000, 4), (0x1f974, 0x90f10, 4), (0x1f978, 0x903d0, 4),
            (0x1f98c, 1, 1), (0x1f98e, 0, 1), (0x1f96c, 0x1f904, 4),
            (0x1f970, 0x1f8ec, 4), (0x1fe54, 0, 1), (0x1a378, 1, 2),
            (0x1a37e, duration, 2), (0x1a380, 0, 1), (0x1a382, 0, 1), (0x1378e, aggregate, 4),
        ):
            cpu.mem_write(at, value.to_bytes(size, "big"))
        cpu.mem_write(0x90000, bytes([0xa5])*0x7d00)
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
        cpu.reg_write(UC_M68K_REG_A4, 0x1234)
        cpu.reg_write(UC_M68K_REG_A7, 0xafff0)
        cpu.mem_write(0xafff0, (0xa0000).to_bytes(4, "big"))
        glyphs, positions, calls = bytearray(), [], []

        def hook(machine, address, _size, _data):
            if address in (0x3518e, 0x316f8, 0x30860):
                calls.append(address)
            if address == 0x1fbe6:
                glyphs.append(machine.reg_read(UC_M68K_REG_D0) & 255)
                positions.append(int.from_bytes(machine.mem_read(0x1f974, 4), "big"))
        cpu.hook_add(UC_HOOK_CODE, hook)
        cpu.emu_start(0x3083a, 0xa0000, count=200000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0xa0000
        assert calls == ([0x316f8, 0x3518e, 0x30860] if not duration else [0x316f8, 0x30860])
        assert glyphs == expected and positions == list(range(0x90f10, 0x90f1b))
        for at, value, size in ((0x1f974, 0x90f1b, 4), (0x1fe54, 0, 1),
                                (0x1f98c, 0, 1), (0x1f98e, 0, 1)):
            assert int.from_bytes(cpu.mem_read(at, size), "big") == value
        if not duration:
            assert cpu.mem_read(0x354c6, 10) == bytes.fromhex("00000000000000020000")
        font = cpu.mem_read(0x1f46e, 0x2f8)
        for x, ch in enumerate(expected):
            for y in range(8):
                bits = font[(ch-0x20)*8+y]
                for plane in range(4):
                    color = cpu.mem_read(0x1f904+2*plane+1, 1)[0]
                    assert cpu.mem_read(0x90f10+x+y*40+plane*8000, 1)[0] == ((0xa5 & ~bits) | (color & bits))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("adf_or_zip")
    verify(read_adf(parser.parse_args().adf_or_zip))
    print("Verified five Shuttle duration paths")
