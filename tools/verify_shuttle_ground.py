import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify the bounded shuttle ground label")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x3064c, 0x24, "230036b05d763773035147fd86563d4aa6765d6fd7c09d3422dba5a01c4836b1"),
    (0x1c622, 2, "f8138cc06eeaf6dd63b3bd80f58cff979651a5d10973363ca563407fec0fcfd5"),
    (0x1d46b, 15, "6e337e1050d67d5fa4d70ead3d0c4e425374e6d3ffb916c04fb82a19811e79ab"),
):
    offset = address - 0x13000
    assert hashlib.sha256(stage[offset:offset+size]).hexdigest() == digest
cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0, 0x100000)
cpu.mem_write(0x13000, stage)
for at, value, size in ((0x19d30,0x1a376,4),(0x1a376,1,4),(0x1f97c,0x1c482,4),
        (0x1f168,0x90000,4),(0x1f99c,0x1f46e,4),(0x1f9a0,1,4),
        (0x1f96c,0x1f964,4),(0x1f970,0x1f8ec,4),
        (0x1f974,0x90282,4),(0x1f98c,1,1),(0x1f964,0,8)):
    cpu.mem_write(at,value.to_bytes(size,"big"))
cpu.mem_write(0x1f964, bytes(15-i for i in range(8)))
cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
cpu.reg_write(UC_M68K_REG_A4, 0x1c479)
cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
glyphs = []
def hook(uc, address, size, _):
    if address == 0x1fbe6:
        glyphs.append(uc.reg_read(UC_M68K_REG_D0) & 255)
cpu.hook_add(UC_HOOK_CODE, hook)
cpu.emu_start(0x3064c, 0x3065e, count=100000)
assert cpu.reg_read(UC_M68K_REG_PC) == 0x3065e
assert glyphs == list(stage[0x1d46b-0x13000:0x1d479-0x13000])
assert bytes(cpu.mem_read(0x1f974,4)) == (0x90290).to_bytes(4,"big")
for x, glyph in enumerate(glyphs):
    for y in range(8):
        bits = stage[0x1f46e-0x13000+(glyph-0x20)*8+y]
        for plane in range(4):
            expected = (15-(2*plane+1)) & bits
            assert bytes(cpu.mem_read(0x90282+x+y*40+plane*8000,1)) == bytes((expected,))
print("PASS: shuttle ground label and cursor")
