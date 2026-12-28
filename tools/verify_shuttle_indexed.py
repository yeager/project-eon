import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify shuttle indexed text and name")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x305d8, 0x44, "bc21de90de82ff17553c20162f057ebccc1647d9c9d10f6bfe5b960e32076e72"),
    (0x1c614, 2, "618a9439f5d9a009692949080715c38f0ab9dcb31aad67527e5f32430efbeb26"),
    (0x1d36a, 8, "22246318966600a6643e399e492919d38947303d65b057c47492085db5dcc06d"),
    (0x1c46c, 14, "bfa27de0fd87ce2ac91a1fa9c3f238e38fbe756a34133e153f9de2839679e018"),
    (0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"),
):
    offset = address - 0x13000
    assert hashlib.sha256(stage[offset:offset+size]).hexdigest() == digest
cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0, 0x100000)
cpu.mem_write(0x13000, stage)
cpu.mem_write(0x50000, bytes(0x7d00))
def put(at, value, size):
    cpu.mem_write(at, value.to_bytes(size, "big"))
for at, value, size in ((0x19d30,0x1a376,4),(0x1a376,1,4),(0x1f97c,0x1c482,4),
        (0x1f168,0x50000,4),(0x1f99c,0x1f46e,4),(0x1f9a0,1,4)):
    put(at,value,size)
for i in range(8):
    put(0x1f94c+i,15-i,1)
    put(0x1f8ec+i,i,1)
cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
glyphs = []
def hook(uc, address, size, _):
    if address == 0x1fbe6:
        glyphs.append(uc.reg_read(UC_M68K_REG_D0) & 255)
cpu.hook_add(UC_HOOK_CODE, hook)
cpu.emu_start(0x305d8, 0x3064c, count=100000)
assert cpu.reg_read(UC_M68K_REG_PC) == 0x3064c
assert bytes(cpu.mem_read(0x1f974,4)) == (0x50282).to_bytes(4,"big")
assert bytes(cpu.mem_read(0x305ba,2)) == (0x32).to_bytes(2,"big")
assert bytes(cpu.mem_read(0x1f96c,8)) == bytes.fromhex("0001f9640001f8ec")
assert glyphs == list(stage[0x1c46c-0x13000:0x1c479-0x13000])
for x, glyph in enumerate(glyphs):
    for y in range(8):
        bits = stage[0x1f46e-0x13000+(glyph-0x20)*8+y]
        for plane in range(4):
            expected = (15-(2*plane+1)) & bits
            assert bytes(cpu.mem_read(0x50142+x+y*40+plane*8000,1)) == bytes((expected,))
assert bytes(cpu.mem_read(0x1f974,4)) == (0x50282).to_bytes(4,"big")
print("PASS: indexed control stream and shuttle name")
