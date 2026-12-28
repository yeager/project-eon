"""Verify the bounded Production text calls against original Atari CPU code."""
import argparse
import hashlib
import zipfile

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    args = parser.parse_args()
    intro = intro_from_archive(args.disk1)
    with zipfile.ZipFile(args.disk1) as archive:
        disk = archive.read(archive.namelist()[0])
    assert disk[0xacf5:0xacf9] == b"None"
    assert disk[0x22271:0x22276] == b"N}ant"
    assert disk[0x26eeb:0x26ef0] == b"Keine"
    languages = bytearray()
    for track in range(0x10e00 // 0x1200, (0x10e00 + 0x5100 + 0x11ff) // 0x1200):
        offset = ((track % 80) * 2 + track // 80) * 0x1200
        languages.extend(disk[offset:offset + 0x1200])
    for language in range(3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, bytes(intro))
        if language:
            start = (language - 1) * 0x2880
            cpu.mem_write(0x144cc, bytes(languages[start:start + 0x2880]))
        def put(address, value, size):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        for address, value, size in (
            (0x16e40, 0x71100, 4), (0x178e4, 0x144cc, 4),
            (0x178f4, 0, 1), (0x178f6, 0, 1), (0x17904, 0x173d6, 4),
            (0x17908, 1, 4), (0x178dc, 0x71100, 4), (0x178e0, 0x75c29, 4),
            (0x178d4, 0x178cc, 4), (0x178d8, 0x17854, 4),
        ):
            put(address, value, size)
        touched = set()
        def write(_cpu, _access, address, size, _value, _data):
            touched.update(range(address, address + size))
        cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=0x71100, end=0x78dff)
        for pc, value in ((0x17b18, 0x78), (0x17a56, 0x1f27),
                          (0x17916, 0xf00), (0x17b18, 0x4a)):
            cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
            cpu.reg_write(UC_M68K_REG_D0, value)
            put(0x79ffc, 0x90000, 4)
            cpu.emu_start(pc, 0x90000, count=3_000_000)
            assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        pixels = bytes(cpu.mem_read(address, 1)[0] for address in sorted(touched))
        expected = (
            (608, "b8eac8496961f306b9477a9ace3613cf190b08fa77313f19f66ba3223be6d3fc"),
            (512, "d54c045b04139d43f4dcce237f276af0e08eca88683f40fbf13757beed7bea48"),
            (512, "bc582d723aeb705c06a68559a2ff1f48cf4fd7506cc692f4740f409de60983ef"),
        )
        assert (len(touched), hashlib.sha256(pixels).hexdigest()) == expected[language]
    print("Verified Production text for all three languages")


if __name__ == "__main__":
    main()
