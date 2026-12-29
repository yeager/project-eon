#!/usr/bin/env python3
"""Verify the bounded Shuttle text return and its actual caller in the original CPU image."""
import argparse
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A4, UC_M68K_REG_A7,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(adf):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, adf[0x5b000:])
    for at, value, size in (
        (0x19d30, 0x1a376, 4), (0x1a378, 1, 2), (0x1a385, 0, 1),
        (0x1f168, 0x90000, 4), (0x1f974, 0x90f1b, 4),
        (0x1f98c, 0, 1), (0x1f98e, 0, 1), (0x1fe54, 0, 1),
        (0x222b2, 0x21982, 4), (0x222b6, 0, 4),
    ):
        cpu.mem_write(at, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A0, 0x1a376)
    cpu.reg_write(UC_M68K_REG_A4, 0x1d780)
    cpu.reg_write(UC_M68K_REG_A7, 0xafff0)
    cpu.mem_write(0xafff0, bytes.fromhex("00030580 000302fe 00030304"))
    calls = []

    def hook(machine, address, _size, _data):
        if address in (0x30870, 0x30580, 0x2d4aa):
            calls.append(address)
    cpu.hook_add(UC_HOOK_CODE, hook)
    cpu.emu_start(0x30870, 0x2d4aa, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x2d4aa and calls == [0x30870, 0x30580]
    sp = cpu.reg_read(UC_M68K_REG_A7)
    assert int.from_bytes(cpu.mem_read(sp, 4), "big") == 0x30586
    assert cpu.reg_read(UC_M68K_REG_A0) == 0x1a376


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("adf_or_zip")
    verify(read_adf(parser.parse_args().adf_or_zip))
    print("Verified Shuttle caller return to VBeamPos boundary")
