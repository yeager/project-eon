#!/usr/bin/env python3
"""Verify the Shuttle input wait and its return to the title loop."""
import argparse
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(adf):
    for word in (0, 1, 2, 3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0, adf[0x5b000:])
        for at, value, size in (
            (0x1ee16, 0, 1), (0x1ffd4, word, 2), (0x1ffd8, 1, 1),
            (0x1ffd9, 1, 1), (0x222be, 0, 1), (0xafff0, 0x4057a, 4),
        ):
            cpu.mem_write(at, value.to_bytes(size, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0xafff0)
        if word:
            def wait_hook(machine, address, _size, _data):
                if address == 0x1f3ea:
                    machine.emu_stop()
            hook = cpu.hook_add(UC_HOOK_CODE, wait_hook)
            cpu.emu_start(0x223e4, 0x4057a, count=100)
            assert cpu.reg_read(UC_M68K_REG_PC) == 0x1f3ea
            cpu.hook_del(hook)
            cpu.mem_write(0x1ffd4, bytes(2))
            cpu.emu_start(0x1f3ea, 0x4057a, count=100)
        else:
            cpu.emu_start(0x223e4, 0x4057a, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x4057a
        assert cpu.reg_read(UC_M68K_REG_A7) == 0xafff4
        assert cpu.mem_read(0x1ffd9, 1) == bytes(1)
        assert cpu.mem_read(0x222be, 1) == bytes(1)

    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, adf[0x5b000:])
    for at, value, size in (
        (0x20291, 0, 1), (0x20290, 0, 1), (0x1ffc8, 12, 2),
        (0x40414, 3, 2), (0x40410, 123, 4), (0x1bf36, 0, 1),
    ):
        cpu.mem_write(at, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xafff0)
    cpu.emu_start(0x4057a, 0x1f238, count=100)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1f238
    assert int.from_bytes(cpu.mem_read(0x40414, 2), "big") == 12
    assert int.from_bytes(cpu.mem_read(0x40410, 4), "big") == 0
    # Supply an empty response to the external input service.
    sp = cpu.reg_read(UC_M68K_REG_A7)
    target = int.from_bytes(cpu.mem_read(sp, 4), "big")
    cpu.reg_write(UC_M68K_REG_A7, sp + 4)
    cpu.reg_write(UC_M68K_REG_D0, 0)
    cpu.emu_start(target, 0x40574, count=100)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x40574


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    verify(read_adf(parser.parse_args().adf_or_zip))
    print("Verified Shuttle input wait and title-loop return")
