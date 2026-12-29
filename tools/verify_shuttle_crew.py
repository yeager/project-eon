#!/usr/bin/env python3
"""Verify the bounded shuttle crew drawing against the original 68000 code."""
import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser()
parser.add_argument("disk1")
data = read_adf(parser.parse_args().disk1)
stage = data[0x5b000:]
for at, size, digest in (
    (0x306be, 0x30, "3da93966d866a36fb39b88e64b180fa729467d79783b640f06c8f7a2005c32c2"),
    (0x1fe88, 0x20, "e2030ef525ebbe263034714963770e7ee9a74cb849f0b5df532c69f579c3d4c0"),
    (0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"),
):
    assert hashlib.sha256(stage[at:at+size]).hexdigest() == digest
for source, stream, size, digest, label in (
    (0x7838f, 0x1d38f, 16, "47d3dfc3e21b80c89f0db47051c464fa1bd9ca6a0cf0ef5ef1726cee54dc2812", b"Crew: "),
    (0x143fa, 0x1d47c, 20, "04fb4224472528df96124b5d5d3e7bebda8db6b653f504c61099237e7c69715e", b"Equipage: "),
    (0x16ccd, 0x1d4cf, 16, "47d3dfc3e21b80c89f0db47051c464fa1bd9ca6a0cf0ef5ef1726cee54dc2812", b"Crew: "),
):
    selected = data[source:source+size]
    assert hashlib.sha256(selected).hexdigest() == digest
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, stage)
    cpu.mem_write(stream, selected)
    for at, value, width in (
        (0x1f168, 0x90000, 4), (0x1f974, 0x905aa, 4), (0x1f98c, 1, 1),
        (0x1f98e, 0, 1), (0x1f99c, 0x1f46e, 4), (0x1f9a0, 1, 4),
        (0x1f96c, 0x1f95c, 4), (0x1f970, 0x1f8ec, 4), (0x1f97c, 0x1c482, 4),
        (0x1a376, 0, 2), (0x1fe54, 0, 1),
    ):
        cpu.mem_write(at, value.to_bytes(width, "big"))
    bg, fg = bytes(range(8)), bytes(range(8, 16))
    cpu.mem_write(0x1f8ec, bg)
    cpu.mem_write(0x1f8f4, fg)
    cpu.mem_write(0x90000, bytes([0xa5])*0x7d00)
    cpu.mem_write(0xafff8, stream.to_bytes(4, "big"))
    cpu.reg_write(UC_M68K_REG_A7, 0xafff8)
    cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
    glyphs = []
    writes = set()
    def write_hook(_uc, _access, address, size, _value, _data):
        if 0x90000 <= address < 0x97d00:
            writes.update(range(address, address+size))
    cpu.hook_add(UC_HOOK_MEM_WRITE, write_hook)
    def hook(uc, address, _size, _data):
        if address == 0x1fbe6:
            glyphs.append(uc.reg_read(UC_M68K_REG_D0) & 255)
    cpu.hook_add(UC_HOOK_CODE, hook)
    cpu.emu_start(0x306be, 0x306ee, count=100000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x306ee
    assert bytes(glyphs) == label + b" 0"
    assert int.from_bytes(cpu.mem_read(0x1f974, 4), "big") == 0x90a02 + len(label) + 2
    assert int.from_bytes(cpu.mem_read(0x1f96c, 4), "big") == 0x1f8f4
    for x, glyph in enumerate(glyphs):
        for y in range(8):
            bits = stage[0x1f46e + (glyph - 0x20)*8 + y]
            for plane in range(4):
                expected = (0xa5 & (~bits & 255)) | (fg[plane*2+1] & bits)
                actual = cpu.mem_read(0x90a02+x+y*40+plane*0x1f40, 1)[0]
                assert actual == expected, (hex(source), x, y, plane, actual, expected, hex(min(writes)),hex(max(writes)))
print("PASS: shuttle crew stream, zero value, cursor and planar pixels")
