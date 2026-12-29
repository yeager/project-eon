#!/usr/bin/env python3
"""Verify the Shuttle mode return's two indexed text streams on the 68000."""
import argparse
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(adf):
    image = adf[0x5b000:]
    display = 0x90000
    for index, text in ((2, b" "), (0x13, b"Shuttle ")):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0, image)
        display_bytes = bytes([0xa5]) * 0x7d00
        cpu.mem_write(display, display_bytes)
        cursor = display + 5 * 40 + 4
        for at, value, size in (
            (0x1f168, display, 4), (0x1f97c, 0x1c482, 4),
            (0x1f974, cursor, 4), (0x1f96c, 0x1f964, 4),
            (0x1f970, 0x1f8ec, 4), (0x1f99c, 0x1f46e, 4),
            (0x1f9a0, 1, 4), (0x1f98c, 0, 1), (0x1f98e, 0, 1),
            (0x1f8ec, 0, 8), (0x1f964, 0x00ff00ff00ff00ff, 8),
            (0xafff0, 0xb0000, 4),
        ):
            cpu.mem_write(at, value.to_bytes(size, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0xafff0)
        cpu.reg_write(UC_M68K_REG_D0, index)
        cpu.emu_start(0x1fb9a, 0xb0000, count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0xb0000
        expected = bytearray(display_bytes)
        for col, char in enumerate(text):
            for row in range(8):
                bits = image[0x1f46e + (char - 0x20) * 8 + row]
                for plane in range(4):
                    at = plane * 0x1f40 + 5 * 40 + 4 + row * 40 + col
                    expected[at] = bits
        assert bytes(cpu.mem_read(display, 0x7d00)) == expected
        assert int.from_bytes(cpu.mem_read(0x1f974, 4), "big") == cursor + len(text)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("adf_or_zip")
    verify(read_adf(parser.parse_args().adf_or_zip))
    print("Verified Shuttle return space and label streams")
