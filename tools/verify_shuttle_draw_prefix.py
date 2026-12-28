import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify bounded shuttle draw prefix")
parser.add_argument("disk1")
adf = read_adf(parser.parse_args().disk1)
stage = adf[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
assert hashlib.sha256(stage[0x3021a-0x13000:0x30258-0x13000]).hexdigest() == "7dbf864fa1a420cf8d019292b9eb36d53ad41482353517fe66dad08f26d74739"
for word in (0, 1, 0x3fff, 0x4000, 0x8000, 0xc123):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0x13000, stage)
    record = 0x1a376
    cpu.mem_write(record + 0x16, word.to_bytes(2, "big"))
    cpu.reg_write(UC_M68K_REG_A0, record)
    cpu.reg_write(UC_M68K_REG_D7, 0)
    draw = bool(word & 0xc000)
    stop = 0x30244 if draw else 0x30258
    cpu.emu_start(0x3021a, stop, count=40)
    assert cpu.reg_read(UC_M68K_REG_PC) == stop
    reg = lambda r: cpu.reg_read(r) & 0xffff
    assert reg(UC_M68K_REG_D3) == (0 if not draw else ((word & 0xc000) >> 14))
    assert reg(UC_M68K_REG_D5) == (0x200 if draw else 0x400)
    assert reg(UC_M68K_REG_D6) == (0x8300 if draw else 0x8100)
    assert reg(UC_M68K_REG_D7) == (0 if draw else 0xffff)
    if draw:
        assert reg(UC_M68K_REG_D0) == ((word & 0xc000) >> 14) - 1
    assert cpu.reg_read(UC_M68K_REG_A2) == record + 0x18
    assert cpu.reg_read(UC_M68K_REG_A1) == 0x20a78
print("PASS: six bounded shuttle draw prefixes")
