#!/usr/bin/env python3
"""Verify the bounded Shuttle cargo draw using a pinned original ADF in place.

The display and stack are verifier-owned allocations, not captured hardware.
"""
import argparse
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A7, UC_M68K_REG_D0,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(adf):
    for language, base, expected in (
        (0xc33, None, b"Cargo:free"), (0xd0c, 0x13400, b"Cargo:libre"),
        (0xd22, 0x15c80, b"Fracht:frei"),
    ):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0, adf[0x5b000:])
        if base:
            cpu.mem_write(0x1c482, adf[base:base+0x2880])
            for index in (0xca, 0x50):
                offset = int.from_bytes(adf[base+2*index:base+2*index+2], "big", signed=True)
                start = base + offset
                cpu.mem_write(0x1c482+offset, adf[start:adf.index(0, start)+1])
        for at, value, size in (
            (0x1c5da, language, 2), (0x1f168, 0x90000, 4), (0x1f974, 0x90295, 4),
            (0x1f98c, 1, 1), (0x1f98e, 0, 1), (0x1f99c, 0x1f46e, 4),
            (0x1f9a0, 1, 4), (0x1f96c, 0x1f95c, 4), (0x1f970, 0x1f8ec, 4),
            (0x1f97c, 0x1c482, 4), (0x1a378, 1, 2), (0x1a37b, 0, 1),
        ):
            cpu.mem_write(at, value.to_bytes(size, "big"))
        cpu.mem_write(0x90000, bytes([0xa5])*0x7d00)
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
        cpu.reg_write(UC_M68K_REG_A7, 0xafff0)
        # Return from the preceding status print into the owned continuation.
        status = {0xc33: 0x1d39f, 0xd0c: 0x1d490, 0xd22: 0x1d4df}[language]
        cpu.mem_write(0xafff0, status.to_bytes(4, "big"))
        glyphs, indices = bytearray(), []

        def hook(machine, address, _size, _data):
            if address == 0x1fbce:
                indices.append(machine.reg_read(UC_M68K_REG_D0) & 0xffff)
            if address == 0x1fbe6:
                glyphs.append(machine.reg_read(UC_M68K_REG_D0) & 255)
        cpu.hook_add(UC_HOOK_CODE, hook)
        cpu.emu_start(0x30720, 0x307fa, count=200000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x307fa
        assert indices == [0xca, 0x50] and glyphs == expected
        for at, value, size in ((0x1faec, 0x1002, 2), (0x1f978, 0x903d0, 4),
                                (0x1f974, 0x903d0, 4), (0x1f96c, 0x1f93c, 4)):
            actual = int.from_bytes(cpu.mem_read(at, size), "big")
            assert actual == value, (hex(at), hex(actual), hex(value))
        font = cpu.mem_read(0x1f46e, 0x2f8)
        for pos, chars, fg in ((0x90150, expected.split(b":")[0]+b":", 0x1f964),
                               (0x90290, expected.split(b":")[1], 0x1f93c)):
            for x, ch in enumerate(chars):
                for y in range(8):
                    bits = font[(ch-0x20)*8+y]
                    for plane in range(4):
                        color = cpu.mem_read(fg+2*plane+1, 1)[0]
                        assert cpu.mem_read(pos+x+y*40+plane*8000, 1)[0] == ((0xa5 & ~bits) | (color & bits))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("adf_or_zip")
    verify(read_adf(parser.parse_args().adf_or_zip))
    print("Verified three Shuttle cargo continuations")
