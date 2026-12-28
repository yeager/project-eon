import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify bounded shuttle record return")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
assert hashlib.sha256(stage[0x3024e-0x13000:0x30274-0x13000]).hexdigest() == "cd3f2a2f281bc4b9c0501d4f7362ab97c3611f22d0510b2d54005cf6ddd622a7"
for word in (0, 0x4000, 0x8000, 0xc000):
    for flag in (0, 0x80):
        for condition in (0, 1):
            cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
            cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
            cpu.mem_map(0, 0x100000)
            cpu.mem_write(0x13000, stage)
            record = 0x1a376
            cpu.mem_write(record + 3, bytes((flag, 0, 0x17)))
            cpu.mem_write(record + 0x16, word.to_bytes(2, "big"))
            cpu.mem_write(0x1bf36, bytes((condition,)))
            cpu.mem_write(0x1f168, (0x90000).to_bytes(4, "big"))
            for reg, value in ((UC_M68K_REG_A0, record), (UC_M68K_REG_A7, 0xafffc),
                               (UC_M68K_REG_D7, 0)):
                cpu.reg_write(reg, value)
            # The allocated display and stack are verifier inputs.
            cpu.emu_start(0x3021a, 0x30274, count=200000)
            assert cpu.reg_read(UC_M68K_REG_PC) == 0x30274
            expected = 0 if flag and not condition else (0x8100 if not word else 0x8300) | 0x17
            assert bytes(cpu.mem_read(0x222a6, 2)) == expected.to_bytes(2, "big")
print("PASS: sixteen bounded shuttle record returns")
