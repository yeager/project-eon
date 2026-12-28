import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify the bounded new-shuttle callback")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x302b8, 0x40, "1a1883330190bb714aeb05c3b9b56099248a464b3d88bb084a90b741ce3e9a21"),
    (0x30002, 0xc, "c1b155309c8ec95142f5302089a353262bdce5aa917944247fb450e274019541"),
    (0x2fff8, 0xa, "b2fa4160c2a4f8e2017f7df069cda6b9fa7be6403eb22e29195501031976a447"),
    (0x30b08, 0x26, "8276a9725bd6922ad3f9dff079b4c1ea5823ad0ade6104ce0ccfc54cb940a9c7"),
    (0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2"),
    (0x3fb7a, 14, "ef3b71d0b75c4e0bc6c22483ad3d494e3c00167f728fcf7fb5e3e69c05c18251"),
):
    offset = address - 0x13000
    assert hashlib.sha256(stage[offset:offset+size]).hexdigest() == digest
cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0, 0x100000)
cpu.mem_write(0x13000, stage)
cpu.mem_write(0x19d30, (0x1a376).to_bytes(4, "big"))
cpu.mem_write(0x1a376, bytes((0, 0, 0, 1)))
cpu.mem_write(0x3f7be, bytes.fromhex("a5a0"))
cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
cpu.emu_start(0x302b8, 0x30542, count=300)
assert cpu.reg_read(UC_M68K_REG_PC) == 0x30542
assert bytes(cpu.mem_read(0x222b2, 8)) == bytes.fromhex("0002198200000000")
assert bytes(cpu.mem_read(0x22d34, 2)) == bytes.fromhex("0007")
assert bytes(cpu.mem_read(0x309bd, 1)) == b"\x00"
assert bytes(cpu.mem_read(0x3f7be, 2)) == bytes.fromhex("a5a3")
row = bytes(cpu.mem_read(0x3fb7a, 14))
assert bytes(cpu.mem_read(0x3f7c2, 14)) == row
assert bytes(cpu.mem_read(0x3f7d0, 14)) == row
print("PASS: new-shuttle callback and two queued descriptor rows")
