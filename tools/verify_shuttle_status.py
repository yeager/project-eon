import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify the bounded new-shuttle status setup")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x30542, 0x3c, "b18446a78fe0b9dc791e405370195eec125c6ed5a95bbcda38d8e96da7a337d0"),
    (0x305bc, 0x22, "e14777c6e3e5a76ab59c46490e82b420ccc836212c8fccac7a8a617163ef202f"),
    (0x3161c, 0x3a, "4adf8ad3d8a5d2f881d21872dd5e00bfa6888e18ba42b70af8ce890f679a43e4"),
    (0x1c3b8, 1, "684888c0ebb17f374298b65ee2807526c066094c701bcc7ebbe1c1095f494fc1"),
    (0x2d41a, 0x1e, "980299e6647ce0b21e09580aca2c5afdb87a7a1fe86e67d9544d90ecd2eeb407"),
    (0x30ace, 0x3a, "9c7b12755c268079837e472451bcfdbcd1150f4413cd1deedd52c1f231a6066e"),
):
    offset = address - 0x13000
    assert hashlib.sha256(stage[offset:offset+size]).hexdigest() == digest
cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0, 0x100000)
cpu.mem_write(0x13000, stage)
cpu.mem_write(0x19d30, (0x1a376).to_bytes(4, "big"))
cpu.mem_write(0x1a376, bytes((0, 0, 0, 1)))
cpu.mem_write(0x1a382, bytes((1,)))
cpu.mem_write(0x1a385, bytes((0,)))
cpu.mem_write(0x13006, bytes(2))
source = bytes((i * 13 + i // 64) & 255 for i in range(0x7800))
cpu.mem_write(0x256c0, source)
cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
cpu.emu_start(0x30542, 0x305d8, count=30000)
assert cpu.reg_read(UC_M68K_REG_PC) == 0x305d8
assert bytes(cpu.mem_read(0x1f98e, 1)) == bytes((1,))
assert bytes(cpu.mem_read(0x1f994, 4)) == (0x40).to_bytes(4, "big")
assert bytes(cpu.mem_read(0x1f998, 4)) == (0x1e00).to_bytes(4, "big")
for row in range(480):
    start = row * 64
    assert bytes(cpu.mem_read(0x256c0 + start, 64)) == source[start+32:start+64] * 2
print("PASS: new-shuttle planar status setup and scratch shift")
