#!/usr/bin/env python3
"""Verify the bounded first map block against the source 68000 instructions."""
import argparse
import hashlib
import zipfile

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def physical_range(disk, offset, length):
    result = bytearray()
    while length:
        track, within = divmod(offset, 0x1200)
        start = ((track % 80) * 2 + track // 80) * 0x1200 + within
        count = min(length, 0x1200 - within)
        result.extend(disk[start:start + count])
        offset += count
        length -= count
    return result


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify(path):
    intro = intro_from_archive(path)
    with zipfile.ZipFile(path) as archive:
        disk = archive.read(archive.namelist()[0])
    assert digest(disk) == "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
    boards = (
        "cda76fd5c26dc348a4a06c4b26523b1b89584d7a80410f095883e725c3f6cee4",
        "9773ab77da3e5c1b03889c38f72c39bab12c91e9b0c5c74b1bb1ac478385b424",
        "498701178f27d451a0871ed7589d6936c557ebaade4ceae187ed15bda991c880",
    )
    snapshots = (
        "1f368778a4e78ce87047affbf3b57f83e37cd7860b5fd0deea69001c93e223b2",
        "929986746a3e361ec57bc353d9c1275e2a6a21c7d9bbc136cc2b227ed0e6e43b",
        "aabc70f5f4d493b11d68c0b54c7ac79ebd2c296601b598c77c5e611734549d1b",
    )
    for selection in range(3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, bytes(intro))
        if selection:
            menu = physical_range(disk, 0x10e00, 0x5200)
            start = (selection - 1) * 0x2880
            cpu.mem_write(0x144cc, bytes(menu[start:start + 0x2880]))
        for address, value, size in ((0x25e4, 0, 4), (0x18850, 12, 4),
                                     (0x1e89a, 0x80000, 4)):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.emu_start(0x171e4, 0x171f0, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x171f0
        cpu.emu_start(0x18e6e, 0x18e82, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x18e82
        snapshot = bytes(cpu.mem_read(0x116b4, 0x64c) + cpu.mem_read(0x11e00, 0x5000))
        assert digest(snapshot) == snapshots[selection]
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x26466, 0x265aa, count=200000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x265aa
        assert digest(cpu.mem_read(0x13f8c, 8)) == boards[selection]
        assert digest(cpu.mem_read(0x140a2, 4)) == \
            "4a27b315f7ae08b02b351d2dcdfdb8a03690b4c5f6596b6245abfb3ccee26c29"
        assert int.from_bytes(cpu.mem_read(0x17064, 2), "big") == (0xb7d8, 0xb879, 0xb87a)[selection]
        # Replay the independently bounded straight-line writes and all
        # eight source blocks with the same explicit clock and seed.
        cpu.mem_write(0xb000, bytes(intro))
        if selection:
            cpu.mem_write(0x144cc, bytes(menu[start:start + 0x2880]))
        for address, value, size in ((0x25e4, 0, 4), (0x18850, 12, 4),
                                     (0x1e89a, 0x80000, 4),
                                     (0x16e3c, 0x71100, 4), (0x16e40, 0x71100, 4)):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        cpu.emu_start(0x171e4, 0x171f0, count=100)
        cpu.emu_start(0x18e6e, 0x18e82, count=100)
        cpu.emu_start(0x18eaa, 0x18f2c, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x18f2c
        omitted = ((0x17064, 0x17066), (0x170f0, 0x17100), (0x178d0, 0x178f0),
                   (0x17a50, 0x17a60), (0x17fb0, 0x17fe0), (0x18790, 0x187a0),
                   (0x18800, 0x18900))
        cursor = 0x16e00
        snapshot = bytearray()
        for lo, hi in omitted:
            snapshot.extend(cpu.mem_read(cursor, lo - cursor))
            cursor = hi
        snapshot.extend(cpu.mem_read(cursor, 0x19600 - cursor))
        assert digest(snapshot) == "0d6b783eaa16b0994fddf9d72ed2c0d217eb8a33f336448a010df310a59d1a1d"
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x26466, 0x264d8, count=20000000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x264d8
        all_boards = (
            "34e102680f2f7f9f922023705a20c624504ff869cbf234cd688c81a287b37893",
            "662b5f8d6cb4411d3b6da0d6c67b962d16f5a0be9079391e0175255dbc3a748f",
            "aab7dfc83ae4fd0e8287c694415ca0efb8885c7315ab6b6a3c7993aff170d130",
        )
        outputs = (
            "bee8da8ed8e2047d335bb0182b2b8c4dfaa11214bff8656f2a937f05a833d83e",
            "c0d68c1ea2f541e301875dcc1bf9da05e808ba1c770d431584bfeccfe1e3bd5f",
            "3c63de889cb7273082b50b49f499dc9101819c81877ed070dc1e4227ebb9d8d7",
        )
        assert digest(cpu.mem_read(0x13f8c, 236)) == all_boards[selection]
        assert digest(cpu.mem_read(0x14078, 160)) == outputs[selection]
        assert int.from_bytes(cpu.mem_read(0x17064, 2), "big") == (0xfc34, 0x0d0a, 0x3b13)[selection]
    print("Atari first map block source check passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(parser.parse_args().disk1)
