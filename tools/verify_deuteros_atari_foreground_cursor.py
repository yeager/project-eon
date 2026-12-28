#!/usr/bin/env python3
"""Check source prelude pixels and VBL cursor relocation with original media."""
import argparse
import hashlib
import zipfile
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify(path):
    intro = intro_from_archive(path)
    with zipfile.ZipFile(path) as archive:
        disk = archive.read(archive.namelist()[0])
    menu = bytearray()
    for track in range(0x10e00 // 0x1200, (0x10e00 + 0x5200 + 0x11ff) // 0x1200):
        offset = ((track % 80) * 2 + track // 80) * 0x1200
        menu.extend(disk[offset:offset + 0x1200])
    menu = menu[:0x5200]
    expected = (
        "aec8fd9c397d12424be7e1ca2a909d290544b0e2a7388f76c7aa664553139e1b",
        "9f251c566cd52af577df2536b6ccea295f84059856ec2ce82dbc550c22f4f30c",
        "ae98542021a64822b71f4dc780fa5d0d18789a5947ec056c3d734f6c3c39696f",
    )
    for language in range(3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, bytes(intro))
        if language:
            start = (language - 1) * 0x2880
            cpu.mem_write(0x144cc, bytes(menu[start:start + 0x2880]))
        for address, value, size in ((0x178e4, 0x144cc, 4), (0x17904, 0x173d6, 4),
                                      (0x17908, 1, 4), (0x16e40, 0x71100, 4),
                                      (0x178f6, 0, 1)):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.reg_write(UC_M68K_REG_D0, 0x153)
        cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))

        def skip_sound_delay(machine, address, _size, _data):
            if address == 0x17b90:
                machine.reg_write(UC_M68K_REG_PC, 0x17b9a)
            elif address == 0x17b86:
                machine.reg_write(UC_M68K_REG_PC, 0x17b8c)

        cpu.hook_add(UC_HOOK_CODE, skip_sound_delay)
        cpu.emu_start(0x17b30, 0x90000, count=3000000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        assert digest(cpu.mem_read(0x71100, 32000)) == expected[language]
        # Execute the actual save/draw and erase/draw routines at VBL.
        for address, value, size in ((0x2c056, 0x71100, 4), (0x17fd6, 0x18502, 4),
                                      (0x17fd3, 0, 2), (0x17fc2, 320, 2), (0x17fc8, 96, 2)):
            cpu.mem_write(address, value.to_bytes(size, "big"))

        def call(entry):
            cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
            cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
            cpu.emu_start(entry, 0x90000, count=100000)
            assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000

        call(0x1859c)
        cpu.mem_write(0x17fc2, (400).to_bytes(2, "big"))
        cpu.mem_write(0x17fc8, (7).to_bytes(2, "big"))
        call(0x185da)
        call(0x1859c)
        assert bytes(cpu.mem_read(0x17fd3, 2)) == b"\x01\x00"
        assert int.from_bytes(cpu.mem_read(0x18604, 4), "big") == 0x71160
        moved_hashes = (
            "6b882e21e7d6b0c9160133eadd92d656a429ac77a20c871d4f402d5a90c2a1ce",
            "8d3f151ea18383a684cbe1b5a9b2c909dac714b4f0918a34fcd70be6850c234a",
            "b3507f0b1b8a59d7c49639a46d06ca73a2395a00fcdace2145b0427586a1f800",
        )
        assert digest(cpu.mem_read(0x71100, 32000)) == moved_hashes[language]
        assert digest(cpu.mem_read(0x183f8, 256)) == (
            "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1")
        # A map-area position takes the same null-action service branch.
        for address, value, size in ((0x17fce, 0, 2), (0x1a3f6, 0, 4), (0x2a49a, 3, 2)):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        call(0x1a424)
        call(0x1bfc0)
        assert int.from_bytes(cpu.mem_read(0x2a498, 2), "big") == 3
        assert bytes(cpu.mem_read(0x1a3f6, 4)) == bytes(4)
    print("Atari foreground cursor source checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(parser.parse_args().disk1)
