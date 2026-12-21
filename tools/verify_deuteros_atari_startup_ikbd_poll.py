#!/usr/bin/env python3
"""Compare the bounded IKBD poll against the source 68000 routine."""
import argparse
import hashlib
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def verify(intro):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    cpu.mem_write(0x17fbc, bytes([1]))
    cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
    transcript = bytearray()
    for scan in range(256):
        for caps in (0, 1):
            for same in (False, True):
                for joy in (0, 128):
                    for previous_joy in (0, 128):
                        cpu.mem_write(0x18796, bytes([caps, scan if same else 0, previous_joy, 0x55]))
                        cpu.mem_write(0x17fbe, bytes([scan]))
                        cpu.mem_write(0x17fc0, bytes([joy]))
                        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
                        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
                        cpu.emu_start(0x1879a, 0x90000, count=100)
                        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
                        transcript.append(cpu.reg_read(UC_M68K_REG_D0) & 255)
                        transcript.extend(cpu.mem_read(0x18796, 4))
    digest = hashlib.sha256(transcript).hexdigest()
    assert digest == "07e3ef3572619264f22c01230ca6a29d0e9be7e02dd5b5f83b8a76d1d952ead2"
    print("IKBD source transcript", digest)
    return digest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(intro_from_archive(parser.parse_args().disk1))
