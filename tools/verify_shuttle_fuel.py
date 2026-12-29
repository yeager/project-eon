#!/usr/bin/env python3
"""Verify the bounded shuttle fuel stream and comparison with the original CPU code."""
import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser()
parser.add_argument("disk1")
data = read_adf(parser.parse_args().disk1)
stage = data[0x5b000:]
for at, size, digest in (
    (0x30694, 0x24, "1314aadacaf2adc0d18219b6eba27e89b0f5304361887e60b36dc0d26729a6fd"),
    (0x305ea, 0x24, "3622d7d627685835523c0eb0b3f6ef02b27e264f0008ef74dacf4b87feb26a51"),
    (0x1f9f6, 0xa, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948"),
    (0x1fa06, 0x6a, "022836e4c5c407f80c56a1dbd4b61a4dbdeca327385a533a2e58c0e1fbf351ba"),
    (0x1fabc, 0x30, "6b52c1d39e6644a7e014860b7afe7484f72f5eebfd47ef04766a6c53224edb61"),
    (0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"),
):
    assert hashlib.sha256(stage[at:at+size]).hexdigest() == digest
for source, stream, size, digest, text in (
    (0x7837c, 0x1d37c, 19, "78dada5247b65c38d3eff131055b148f31f67844119e3695fc6f8317bd7f9a84", b"Fuel:    t"),
    (0x143e6, 0x1d468, 20, "6f19b85ec3855ec3cb6c2a423cf06726756728bf456e3ecb8efee6f653cd608d", b"Carb.:    t"),
    (0x16cb7, 0x1d4b9, 22, "d1f7116c9ec95d14880b733f63423a94ee1e95cbeff5cca5c2848408a097e369", b"Treibstf:   t"),
):
    assert hashlib.sha256(data[source:source+size]).hexdigest() == digest
    for field in (0, 49, 50, 255):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0, stage)
        cpu.mem_write(stream, data[source:source+size])
        for at, value, width in (
            (0x1f168, 0x90000, 4), (0x1f974, 0x90295, 4), (0x1f98c, 1, 1),
            (0x1f98e, 0, 1), (0x1f99c, 0x1f46e, 4), (0x1f9a0, 1, 4),
            (0x1f96c, 0x1f964, 4), (0x1f970, 0x1f8ec, 4), (0x1f97c, 0x1c482, 4),
            (0x305ba, 50, 2), (0x1a37c, field, 1),
        ):
            cpu.mem_write(at, value.to_bytes(width, "big"))
        cpu.mem_write(0x1f94c, bytes(8-i for i in range(8)))
        cpu.mem_write(0x90000, bytes([0xa5])*0x7d00)
        cpu.mem_write(0xafff8, stream.to_bytes(4, "big"))
        cpu.reg_write(UC_M68K_REG_A7, 0xafff8)
        cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
        glyphs = []
        def hook(uc, address, _size, _data):
            if address == 0x1fbe6:
                glyphs.append(uc.reg_read(UC_M68K_REG_D0) & 255)
        cpu.hook_add(UC_HOOK_CODE, hook)
        stop = 0x306b8 if field >= 50 else 0x306ac
        cpu.emu_start(0x30694, stop, count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC) == stop and bytes(glyphs) == text
        assert cpu.reg_read(UC_M68K_REG_D0) & 65535 == field
        assert bytes(cpu.mem_read(0x1f96c, 4)) == (0x1f94c).to_bytes(4, "big")
        assert bytes(cpu.mem_read(0x1f974, 4)) == (0x905a0 + (11 if size == 22 else 8 if size == 20 else 7)).to_bytes(4, "big")
        for x, glyph in enumerate(glyphs):
            for y in range(8):
                bits = stage[0x1f46e+(glyph-0x20)*8+y]
                for plane in range(4):
                    expected = (0xa5 & (~bits & 255)) | ((7-2*plane) & bits)
                    assert cpu.mem_read(0x905a2+x+y*40+plane*8000, 1)[0] == expected
print("PASS: shuttle fuel stream, patched comparison and both branches")
