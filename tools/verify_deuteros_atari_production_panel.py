"""Verify the empty Production record's clear and panel against the source CPU."""
import argparse
import hashlib
import zipfile

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    args = parser.parse_args()
    intro = bytes(intro_from_archive(args.disk1))
    with zipfile.ZipFile(args.disk1) as archive:
        disk = archive.read(archive.namelist()[0])
    languages = bytearray()
    for track in range(0x10e00 // 0x1200, (0x10e00 + 0x5100 + 0x11ff) // 0x1200):
        offset = ((track % 80) * 2 + track // 80) * 0x1200
        languages.extend(disk[offset:offset + 0x1200])
    for language in range(3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, intro)
        if language:
            start = (language - 1) * 0x2880
            cpu.mem_write(0x144cc, bytes(languages[start:start + 0x2880]))
        for address, value, size in (
            (0x16e40, 0x71100, 4), (0x2c056, 0x71100, 4),
            (0x178e4, 0x144cc, 4), (0x178d4, 0x178bc, 4),
            (0x178d8, 0x17854, 4), (0x178dc, 0x71e10, 4),
            (0x178e0, 0x71100, 4), (0x178f4, 1, 1), (0x178f6, 0, 1),
            (0x17904, 0x173d6, 4), (0x17908, 1, 4), (0x79ffc, 0x11dc6, 4),
        ):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        touched = set()

        def write(_cpu, _access, address, size, _value, _data):
            touched.update(range(address, address + size))

        cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=0x69400, end=0x78dff)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x1ce2e, 0x1ce5c, count=3_000_000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x1ce5c
        for low, high, count, digest in (
            (0x69400, 0x710ff, 1104, "0fab2c596cf14e64f23930c2a085e932eee0c2d81426882c59259c874897cc59"),
            (0x71100, 0x78dff, 1456, "25335f792fb275c304b32f68435ffbaba8b85f1464c1f7fad0e7d85e578eb640"),
        ):
            addresses = sorted(a for a in touched if low <= a <= high)
            pixels = bytes(cpu.mem_read(a, 1)[0] for a in addresses)
            assert len(addresses) == count and hashlib.sha256(pixels).hexdigest() == digest
        assert bytes(cpu.mem_read(0x178dc, 4)) == (0x72541).to_bytes(4, "big")
        assert bytes(cpu.mem_read(0x178f4, 1)) == b"\x00"
    print("Verified Production clear and panel for all three languages")


if __name__ == "__main__":
    main()
