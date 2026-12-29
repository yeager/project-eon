#!/usr/bin/env python3
"""Verify the bounded shuttle fuel value branch against the original 68000 code."""
import argparse
import hashlib
import sys
from pathlib import Path
sys.path.insert(0, str(Path.cwd() / "tools"))
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser()
parser.add_argument("disk1")
data = read_adf(parser.parse_args().disk1)
assert hashlib.sha256(data).hexdigest() == "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38"
stage = data[0x5b000:]
for at, size, digest in (
    (0x306ac, 0x12, "ab600c3534044ba8da98f01590cff2513ae572c8ee7ecf5f3f47719be4c4ede5"),
    (0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5"),
    (0x1fe7a, 0x64, "e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57"),
    (0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"),
):
    assert hashlib.sha256(stage[at:at+size]).hexdigest() == digest
for value in range(256):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, stage)
    def put(at, n, size):
        cpu.mem_write(at, n.to_bytes(size, "big"))
    for at, n, size in (
        (0x1f168, 0x90000, 4), (0x1f974, 0x905a7, 4), (0x1f98c, 1, 1),
        (0x1f98e, 0, 1), (0x1f99c, 0x1f46e, 4), (0x1f9a0, 1, 4),
        (0x1f96c, 0x1f94c, 4), (0x1f970, 0x1f8ec, 4), (0x305ba, 50, 2),
        (0x1a37c, value, 1), (0x1fe54, 0, 1),
    ):
        put(at, n, size)
    cpu.mem_write(0x90000, bytes([0xa5])*0x7d00)
    cpu.reg_write(UC_M68K_REG_A7, 0xafff8)
    cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
    cpu.reg_write(UC_M68K_REG_D0, value)
    glyphs = []
    def hook(uc, address, _size, _data):
        if address == 0x1fbe6:
            glyphs.append(uc.reg_read(UC_M68K_REG_D0) & 255)
    cpu.hook_add(UC_HOOK_CODE, hook)
    start = 0x306ac if value < 50 else 0x306b8
    cpu.emu_start(start, 0x306be, count=100000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x306be
    expected = f"{value:3}".encode()
    assert bytes(glyphs) == expected, (value,bytes(glyphs),expected)
    fg = int.from_bytes(cpu.mem_read(0x1f96c, 4), "big")
    assert fg == (0x1f95c if value < 50 else 0x1f94c)
    assert int.from_bytes(cpu.mem_read(0x1f974, 4), "big") == 0x905aa
    assert cpu.mem_read(0x1fe54, 1)[0] == 0
    for x, ch in enumerate(expected):
        for y in range(8):
            bits = stage[0x1f46e+(ch-0x20)*8+y]
            for plane in range(4):
                bg = 0xa5
                color = cpu.mem_read(fg+2*plane+1, 1)[0]
                assert cpu.mem_read(0x905a7+x+y*40+plane*8000, 1)[0] == ((bg & ~bits) | (color & bits)), (value,x,y,plane,bg,color,bits,cpu.mem_read(0x905a7+x+y*40+plane*8000,1)[0])
print("PASS: shuttle fuel value formatting, colors and both branches, all byte values")
