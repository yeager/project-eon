#!/usr/bin/env python3
"""Verify the bounded Shuttle text-position ABI against admitted Amiga media."""
import argparse
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A4, UC_M68K_REG_A7,
    UC_M68K_REG_D0, UC_M68K_REG_D1, UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(adf):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, adf[0x5b000:])
    display, stream, stack, stop = 0x90000, 0xa0000, 0xafff0, 0xb0000
    for row, column in ((9, 2), (16, 2), (19, 2), (21, 2), (2, 16), (4, 16), (22, 16), (24, 16)):
        cpu.mem_write(0x1f168, display.to_bytes(4, "big"))
        cpu.mem_write(0x1f98e, bytes([0]))
        cpu.mem_write(stream, bytes([column, row]))
        cpu.mem_write(stack, stop.to_bytes(4, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A4, stream)
        cpu.reg_write(UC_M68K_REG_A7, stack)
        cpu.reg_write(UC_M68K_REG_D0, 0)
        cpu.reg_write(UC_M68K_REG_D1, 0)
        cpu.emu_start(0x1fb00, stop, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == stop
        cursor = int.from_bytes(cpu.mem_read(0x1f974, 4), "big")
        assert cursor == display + row * 160 + column
        assert ((cursor - display) % 40) * 8 == column * 8
        assert (cursor - display) // 40 == row * 4


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("adf_or_zip")
    verify(read_adf(parser.parse_args().adf_or_zip))
    print("Verified Shuttle text-position ABI")
