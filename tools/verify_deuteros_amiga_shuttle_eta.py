#!/usr/bin/env python3
"""Verify the bounded Shuttle ETA label using the admitted original 68000 code."""
import argparse
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A7, UC_M68K_REG_D0,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(adf):
    for language, base, expected in ((0xc33, None, b"ETA:"), (0xd0c, 0x13400, b"HEA:"),
                                    (0xd22, 0x15c80, b"GAZ:")):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0, adf[0x5b000:])
        if base:
            cpu.mem_write(0x1c482, adf[base:base+0x2880])
            index = int.from_bytes(adf[base+0x1fc:base+0x1fe], "big", signed=True)
            start = base + index
            cpu.mem_write(0x1c482+index, adf[start:adf.index(0, start)+1])
        for at, value, size in (
            (0x1c5da, language, 2), (0x1f168, 0x90000, 4), (0x1f974, 0x903d0, 4),
            (0x1f978, 0x903d0, 4), (0x1f98c, 1, 1), (0x1f98e, 0, 1),
            (0x1f99c, 0x1f46e, 4), (0x1f9a0, 1, 4), (0x1f96c, 0x1f93c, 4),
            (0x1f970, 0x1f8ec, 4), (0x1f97c, 0x1c482, 4), (0x1faec, 0x1002, 2),
            (0x1a378, 1, 2),
        ):
            cpu.mem_write(at, value.to_bytes(size, "big"))
        cpu.mem_write(0x90000, bytes([0xa5])*0x7d00)
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
        cpu.reg_write(UC_M68K_REG_A7, 0xafff0)
        glyphs, indices = bytearray(), []

        def hook(machine, address, _size, _data):
            if address == 0x1fbce:
                indices.append(machine.reg_read(UC_M68K_REG_D0) & 0xffff)
            if address == 0x1fbe6:
                glyphs.append(machine.reg_read(UC_M68K_REG_D0) & 255)
        cpu.hook_add(UC_HOOK_CODE, hook)
        cpu.emu_start(0x307fa, 0x3083a, count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x3083a and indices == [0xfe] and glyphs == expected
        for at, value, size in ((0x1f974, 0x90f10, 4), (0x1f978, 0x903d0, 4),
                                (0x1f96c, 0x1f904, 4), (0x1faec, 0x1002, 2)):
            assert int.from_bytes(cpu.mem_read(at, size), "big") == value
        font = cpu.mem_read(0x1f46e, 0x2f8)
        for x, ch in enumerate(expected):
            for y in range(8):
                bits = font[(ch-0x20)*8+y]
                for plane in range(4):
                    color = cpu.mem_read(0x1f904+2*plane+1, 1)[0]
                    assert cpu.mem_read(0x90dd0+x+y*40+plane*8000, 1)[0] == ((0xa5 & ~bits) | (color & bits))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("adf_or_zip")
    verify(read_adf(parser.parse_args().adf_or_zip))
    print("Verified three Shuttle ETA labels")
