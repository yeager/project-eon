import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify bounded shuttle glyph staging")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x41f32, 8, "422d202090e09cf185001f759fd1856ef31a96dc485d8e70605c14f5f03c77a0"),
    (0x41a30, 0x38, "8aa6455edf9a46ed5d18c2a024915d646e4c6435947be4e62009da18e7b93842"),
    (0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec"),
    (0x420a6, 4, "5276f0be25d024d0e67e7637b0819dd01d630f6a6984fde4414672becef36db2"),
    (0x69674, 0x120, "94e435f04592e471304210f705df638b848796becdee17c47d79d7c1da4abae9"),
):
    assert hashlib.sha256(stage[address - 0x13000:address - 0x13000 + size]).hexdigest() == digest
for glyph in range(3):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0x13000, stage)
    cpu.mem_write(0xafffc, (0xa0000).to_bytes(4, "big"))
    cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
    cpu.reg_write(UC_M68K_REG_D0, glyph)
    # Stop at the return from the staging subroutine, before shifting.
    from unicorn import UC_HOOK_CODE
    def stop_after_stage(uc, address, size, data):
        if address == 0x41f3a:
            uc.emu_stop()
    cpu.hook_add(UC_HOOK_CODE, stop_after_stage)
    cpu.emu_start(0x41f32, 0xa0000, count=20000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x41f3a
    for plane in range(4):
        for row in range(12):
            for col in range(2):
                src = 0x69674 - 0x13000 + glyph * 8 + row * 24 + col * 4 + plane
                dst = 0x256c0 + plane * 0x1f40 + row * 40 + col
                assert bytes(cpu.mem_read(dst, 1)) == stage[src:src + 1]
print("PASS: three bounded glyph staging paths")

# The display and initial scratch tail are test allocations, not observations.
for glyph in range(3):
    for x in (192, 206, 207):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0x13000, stage)
        for plane in range(4):
            for row in range(12):
                cpu.mem_write(0x256c0 + plane * 0x1f40 + row * 40, bytes(4))
        cpu.mem_write(0x1f168, (0x90000).to_bytes(4, "big"))
        cpu.mem_write(0xafffc, (0xa0000).to_bytes(4, "big"))
        for register, value in ((UC_M68K_REG_A7, 0xafffc), (UC_M68K_REG_D0, glyph),
                                (UC_M68K_REG_D1, x), (UC_M68K_REG_D2, 160)):
            cpu.reg_write(register, value)
        cpu.emu_start(0x41f32, 0xa0000, count=200000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0xa0000
        for row in range(12):
            planes = []
            for plane in range(4):
                src = 0x69674 - 0x13000 + glyph * 8 + row * 24 + plane
                word = int.from_bytes(bytes((stage[src], stage[src + 4], 0, 0)), "big")
                planes.append((word >> (x & 15)).to_bytes(4, "big"))
            for plane in range(4):
                for col in range(4):
                    address = 0x90000 + plane * 0x1f40 + (160 + row) * 40 + (x // 16) * 2 + col
                    assert bytes(cpu.mem_read(address, 1)) == planes[plane][col:col + 1]
print("PASS: nine bounded glyph draws")
