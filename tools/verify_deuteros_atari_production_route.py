"""Verify the bounded Production hover and dispatch against the original CPU."""
import argparse
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D3,
    UC_M68K_REG_D7, UC_M68K_REG_PC,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(path):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro_from_archive(path)))
    def put(address, value, size):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    def get(address, size):
        return int.from_bytes(cpu.mem_read(address, size), "big")
    for address, value, size in (
        (0x17fc2, 20, 2), (0x17fc8, 96, 2), (0x1a412, 0x1967e, 4),
        (0x1a3f6, 0, 4), (0x1a406, 0, 4), (0x1a422, 0, 1),
        (0x29f12, 0x2a866, 4), (0x298a6, 0, 1), (0x29f94, 0, 1),
    ):
        put(address, value, size)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1a55e, 0x1a6da, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1a6da
    assert cpu.reg_read(UC_M68K_REG_D3) & 0xffff == 13
    assert cpu.reg_read(UC_M68K_REG_D7) & 0xffff == 9
    assert get(0x1a402, 2) == 9 and get(0x2a498, 2) == 1
    put(0x1a3f6, 13, 4)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1a4bc, 0x1d264, count=1000000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1d264
    assert get(0x1d208, 2) == 0
    assert get(0x298c2, 4) == 0x29b52 and get(0x298c6, 4) == 0x29bf2
    cpu.emu_start(0x1d264, 0x2c120, count=100000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x2c120
    assert get(0x18884, 1) == 1
    assert cpu.mem_read(0x14484, 6) == cpu.mem_read(0x2c060, 6)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(parser.parse_args().disk1)
    print("Verified Production hover, dispatch and palette request")
