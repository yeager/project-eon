#!/usr/bin/env python3
"""Verify the bounded Atari startup random service with source 68000 code."""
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
    for address, value, size in ((0x25e4, 0, 4), (0x18850, 0, 4),
                                 (0x1e89a, 0x80000, 4)):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.emu_start(0x171e4, 0x171f0, count=100)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x171f0
    cpu.emu_start(0x18e6e, 0x18e82, count=100)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x18e82
    assert hashlib.sha256(cpu.mem_read(0x196b4, 0x8000)).hexdigest() == \
        "0013d516a62ea5e74439085831a3dbb1939d3c7653c77365cb0d9994124bc916"
    transcript = bytearray()
    for incoming in (0, 0xabcdef01, 0x12340000, 0xffffffff):
        seed = int.from_bytes(cpu.mem_read(0x17064, 2), "big")
        if seed & 0x8000:
            break
        address = 0x196b4 + (seed & 0xfffe)
        cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.reg_write(UC_M68K_REG_D0, incoming)
        cpu.emu_start(0x17066, 0x90000, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        transcript.extend(cpu.reg_read(UC_M68K_REG_D0).to_bytes(4, "big"))
        transcript.extend(address.to_bytes(4, "big"))
        transcript.extend(cpu.mem_read(0x17064, 2))
    digest = hashlib.sha256(transcript).hexdigest()
    assert len(transcript)==40 and digest=="81bba23ec274fb745565930f1013183d5748e0f17afe442c6e37812018840cc4"
    print("Random source transcript", len(transcript)//10, digest)
    return digest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(intro_from_archive(parser.parse_args().disk1))
