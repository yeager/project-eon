#!/usr/bin/env python3
"""Verify the bounded Shuttle graphics calls with explicit test service hooks."""
import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A1, UC_M68K_REG_A2,
    UC_M68K_REG_A6, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_D1,
    UC_M68K_REG_D2, UC_M68K_REG_D3, UC_M68K_REG_D4, UC_M68K_REG_D5,
    UC_M68K_REG_D6, UC_M68K_REG_D7, UC_M68K_REG_PC, UC_M68K_REG_SR,
)


def verify(adf):
    image = adf[0x5b000:]
    assert hashlib.sha256(image[0x2d4aa:0x2d4f8]).hexdigest() == \
        "4608068fd2a6c89bd67b8c7c6ece85a60e29479d676b1691dfe850fb0a2bba52"
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, image)
    library, dest = 0xb0000, 0x90000
    cpu.mem_write(0x12fec, library.to_bytes(4, "big"))
    cpu.mem_write(0x12e3a, bytes.fromhex("0028 00c8 0004 0000"))
    for plane in range(4):
        cpu.mem_write(0x12e42 + plane * 4, (dest + plane * 8000).to_bytes(4, "big"))
    initial = bytes([0xa5]) * 32000
    cpu.mem_write(dest, initial)
    # Test stubs are RTS instructions. Their behavior is an explicit test
    # policy, not evidence of the original graphics.library implementation.
    vectors = [library - 0x180, library - 0x1e, library - 0xe4]
    for vector in vectors:
        cpu.mem_write(vector, bytes.fromhex("4e75"))
    calls = []

    def hook(machine, address, _size, _data):
        if address == vectors[0]:
            calls.append("beam")
            machine.reg_write(UC_M68K_REG_D0, 0xd3 if calls.count("beam") == 1 else 0xd4)
        elif address == vectors[1]:
            calls.append("blit")
            assert machine.reg_read(UC_M68K_REG_A0) == 0x25670
            assert machine.reg_read(UC_M68K_REG_A1) == 0x12e3a
            assert machine.reg_read(UC_M68K_REG_A2) == 0
            regs = (UC_M68K_REG_D0, UC_M68K_REG_D1, UC_M68K_REG_D2, UC_M68K_REG_D3,
                    UC_M68K_REG_D4, UC_M68K_REG_D5, UC_M68K_REG_D6, UC_M68K_REG_D7)
            assert [machine.reg_read(r) & 0xffff for r in regs] == [0, 0, 64, 23, 240, 120, 0xc0, 15]
            for plane in range(4):
                source = int.from_bytes(machine.mem_read(0x25678 + plane * 4, 4), "big")
                for row in range(120):
                    machine.mem_write(dest + plane * 8000 + (row + 23) * 40 + 8,
                        bytes(machine.mem_read(source + row * 64, 30)))
        elif address == vectors[2]:
            calls.append("wait")

    cpu.hook_add(UC_HOOK_CODE, hook)
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xafff0)
    cpu.mem_write(0xafff0, (0x30586).to_bytes(4, "big"))
    cpu.emu_start(0x2d4aa, 0x30586, count=100)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x30586
    assert calls == ["beam", "beam", "blit", "wait"]
    expected = bytearray(initial)
    for plane in range(4):
        source = int.from_bytes(image[0x25678 + plane * 4:0x2567c + plane * 4], "big")
        for row in range(120):
            offset = plane * 8000 + (row + 23) * 40 + 8
            expected[offset:offset + 30] = image[source + row * 64:source + row * 64 + 30]
    assert bytes(cpu.mem_read(dest, 32000)) == expected


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("adf_or_zip")
    verify(read_adf(parser.parse_args().adf_or_zip))
    print("Verified Shuttle VBeamPos, BltBitMap and WaitBlit caller")
