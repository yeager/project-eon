import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify bounded shuttle panel copy")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x20b18, 8, "ee6c73eb3c47b640ec1a3a07609d87f9be00392da778e8a0d4554ade34216b97"),
    (0x3027a, 0x3e, "7e58bf04ec868296325d95de7fe49d67ce5be512fccf11addb7a587dd28be700"),
    (0x1c486, 2, "d48f353d612281f41abaf52bd1e13a6d7273f188f519d167d4c0731e9039c207"),
    (0x1c7d1, 2, "869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4"),
):
    assert hashlib.sha256(stage[address-0x13000:address-0x13000+size]).hexdigest() == digest
cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0, 0x100000)
cpu.mem_write(0x13000, stage)
def put(at, value, size):
    cpu.mem_write(at, value.to_bytes(size, "big"))
for at, value in ((0x1f97c, 0x1c482), (0x1f168, 0x50000), (0x1f974, 0x50005),
                  (0x1f99c, 0x1f46e), (0x1f9a0, 1), (0x1f96c, 0x1f964), (0x1f970, 0x1f8ec)):
    put(at, value, 4)
for i in range(8):
    put(0x1f8ec+i, i+1, 1)
    put(0x1f964+i, 15-i, 1)
source = bytes((i * 13 + i // 257) & 255 for i in range(0x7d00))
cpu.mem_write(0x50000, source)
cpu.mem_write(0x256c0, bytes([0x55]) * 0x7d00)
put(0xafffc, 0x3027a, 4)
cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
glyphs = []
def hook(uc, address, size, _):
    if address == 0x1fbe6:
        glyphs.append(uc.reg_read(UC_M68K_REG_D0) & 255)
cpu.hook_add(UC_HOOK_CODE, hook)
cpu.emu_start(0x20b18, 0x302b8, count=30000)
assert cpu.reg_read(UC_M68K_REG_PC) == 0x302b8
assert glyphs == [32]
assert int.from_bytes(cpu.mem_read(0x1f974, 4), "big") == 0x50006
for plane in range(4):
    for row in range(120):
        src = 0x3a0 + plane*8000 + row*40
        dst = 0x256e0 + plane*7680 + row*64
        assert bytes(cpu.mem_read(dst, 30)) == source[src:src+30]
        assert bytes(cpu.mem_read(dst+30, 34)) == bytes([0x55])*34
print("PASS: shuttle space and four-plane panel copy")
