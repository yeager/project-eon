import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify bounded shuttle planet text")
parser.add_argument("disk1")
disk = read_adf(parser.parse_args().disk1)
stage = disk[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022"),
    (0x1e882, 2, "2c9b7c62fc9ebe62b19f1be6c6b20f1b3388f3d0a380c2177e3be79cab4a8771"),
    (0x1e9da, 4, "bd4971c53e6d56e2f85e7147bb6d02360c0b018d6862a6e46c2c787ba273c0d5"),
):
    assert hashlib.sha256(stage[address-0x13000:address-0x13000+size]).hexdigest() == digest
for source, expected in ((None, "Earth"), (0x181d8, "Erde"), (0x15958, "Terre")):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0x13000, stage)
    if source:
        cpu.mem_write(0x1e9da, disk[source:source+4])
    def put(at, value, size):
        cpu.mem_write(at, value.to_bytes(size, "big"))
    put(0x1f168, 0x50000, 4)
    put(0x1f974, 0x50000, 4)
    put(0x1f98e, 0, 1)
    put(0x1f99c, 0x1f46e, 4)
    put(0x1f9a0, 1, 4)
    put(0x1f96c, 0x1f964, 4)
    put(0x1f970, 0x1f8ec, 4)
    for i in range(8):
        put(0x1f8ec+i, i+1, 1)
        put(0x1f964+i, 15-i, 1)
    put(0xafffc, 0x90000, 4)
    cpu.reg_write(UC_M68K_REG_D0, 0x80000000)
    cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
    glyphs = []
    def hook(uc, address, size, _):
        if address == 0x1fbe6:
            glyphs.append(chr(uc.reg_read(UC_M68K_REG_D0) & 255))
    cpu.hook_add(UC_HOOK_CODE, hook)
    cpu.emu_start(0x1ff08, 0x90000, count=5000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    assert "".join(glyphs) == expected
    assert int.from_bytes(cpu.mem_read(0x1f974, 4), "big") == 0x50000 + len(expected)
    for x, glyph in enumerate(expected):
        for y in range(8):
            bits = stage[0x1f46e-0x13000 + (ord(glyph)-0x20)*8+y]
            for plane in range(4):
                bg, fg = 2*plane+2, 14-2*plane
                pixel = (bg & (~bits & 255)) | (fg & bits)
                address = 0x50000+x+y*0x28+plane*0x1f40
                assert cpu.mem_read(address, 1)[0] == pixel
print("PASS: three bounded Earth planet text variants")
