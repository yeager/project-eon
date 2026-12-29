#!/usr/bin/env python3
"""Verify the bounded indexed shuttle name draw against the original CPU code."""
import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser()
parser.add_argument("disk1")
data = read_adf(parser.parse_args().disk1)
stage = data[0x5b000:]
for address, size, digest in (
    (0x3065e, 0x26, "8dc5afce1146de043349f4338109a07f022a0e4d89b6e380f9c42fd8b10ad5c8"),
    (0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022"),
    (0x1e882, 2, "2c9b7c62fc9ebe62b19f1be6c6b20f1b3388f3d0a380c2177e3be79cab4a8771"),
    (0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a"),
    (0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82"),
    (0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"),
    (0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"),
):
    assert hashlib.sha256(stage[address:address+size]).hexdigest() == digest
for source, name in ((0x799da, b"Earth"), (0x15958, b"Terre"), (0x181d8, b"Erde")):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, stage)
    cpu.mem_write(0x1e9da, data[source:source+4])
    for at, value, size in (
        (0x19d30, 0x1a376, 4), (0x1a378, 0, 2), (0x1a382, 0, 1),
        (0x1f168, 0x90000, 4), (0x1f974, 0x90290, 4), (0x1f98c, 1, 1),
        (0x1f98e, 0, 1), (0x1f99c, 0x1f46e, 4), (0x1f9a0, 1, 4),
        (0x1f96c, 0x1f964, 4), (0x1f970, 0x1f8ec, 4),
    ):
        cpu.mem_write(at, value.to_bytes(size, "big"))
    cpu.mem_write(0x1f964, bytes(15-i for i in range(8)))
    cpu.mem_write(0x90000, bytes([0xa5])*0x7d00)
    cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
    cpu.reg_write(UC_M68K_REG_A4, 0x1c479)
    cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
    glyphs = []
    def hook(uc, address, _size, _data):
        if address == 0x1fbe6:
            glyphs.append(uc.reg_read(UC_M68K_REG_D0) & 255)
    cpu.hook_add(UC_HOOK_CODE, hook)
    cpu.emu_start(0x3065e, 0x30694, count=100000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x30694 and bytes(glyphs) == name
    assert bytes(cpu.mem_read(0x1f974, 4)) == (0x90290+len(name)).to_bytes(4, "big")
    for x, glyph in enumerate(glyphs):
        for y in range(8):
            bits = stage[0x1f46e+(glyph-0x20)*8+y]
            for plane in range(4):
                expected = (0xa5 & (~bits & 255)) | ((14-2*plane) & bits)
                assert cpu.mem_read(0x90290+x+y*40+plane*8000, 1)[0] == expected
print("PASS: shuttle indexed name, transparent pixels and cursor")
