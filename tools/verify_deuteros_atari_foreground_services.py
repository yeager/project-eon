#!/usr/bin/env python3
"""Check the first foreground cursor/input service path on source 68000 code."""
import argparse
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC, UC_M68K_REG_SR
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(path):
    intro = intro_from_archive(path)
    for entry, expected in ((0x1a424, [(0x1a422, 1, 0), (0x18b69, 1, 0),
                                       (0x2a498, 2, 1), (0x2a498, 2, 3)]),
                             (0x1bfc0, [])):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, bytes(intro))
        for address, value, size in ((0x17fc2, 320, 2), (0x17fc8, 96, 2),
                                     (0x2a49a, 3, 2), (0x79ffc, 0x90000, 4)):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        writes = []
        def record(_cpu, _access, address, size, value, _data):
            if not 0x79000 <= address < 0x80000:
                writes.append((address, size, value))
        cpu.hook_add(UC_HOOK_MEM_WRITE, record)
        cpu.emu_start(entry, 0x90000, count=1000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        assert writes == expected, (hex(entry), writes)
    print("Atari first foreground services source check passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(parser.parse_args().disk1)
