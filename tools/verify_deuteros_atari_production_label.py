"""Verify the empty Production label and return state against the source CPU."""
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
    expected = (
        (256, "de88e041e40aff5cdc2654ce3ae54013e25523d851f865a770c168aa662c26c3"),
        (160, "f7c193b15a22bc11597572f130a8810693a9250c2b3f99542060c7939dc7e7af"),
        (160, "e13af38f8f4453cbb4c2b6d77d001c7bf4ba32062d0438c493453a37d51c0e86"),
    )
    for language in range(3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, intro)
        if language:
            start = (language - 1) * 0x2880
            cpu.mem_write(0x144cc, bytes(languages[start:start + 0x2880]))
        for address, value, size in (
            (0x16e40, 0x71100, 4), (0x11dc6, 0, 4), (0x178e4, 0x144cc, 4),
            (0x178d4, 0x178cc, 4), (0x178d8, 0x17854, 4), (0x178dc, 0x772f9, 4),
            (0x178e0, 0x71100, 4), (0x178f4, 0, 1), (0x178f6, 0, 1),
            (0x17904, 0x173d6, 4), (0x17908, 1, 4), (0x79ffc, 0x11dc6, 4),
        ):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        touched = set()

        def write(_cpu, _access, address, size, _value, _data):
            touched.update(range(address, address + size))

        cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=0x71100, end=0x78dff)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x1cef0, 0x1cf52, count=3_000_000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x1cf52
        pixels = bytes(cpu.mem_read(a, 1)[0] for a in sorted(touched))
        assert (len(touched), hashlib.sha256(pixels).hexdigest()) == expected[language]
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, intro)
    for address, value, size in (
        (0x11d1e, 0x11dc6, 4), (0x11dc6, 0, 4), (0x1d208, 0, 2),
        (0x18b68, 0, 1), (0x29f12, 0x2a866, 4), (0x298a6, 0, 1),
        (0x29f94, 0, 1), (0x298a8, 0, 2), (0x79ffc, 0x1a54c, 4),
        (0x13e88, 0x80000000, 4), (0x13e8c, 0xf1, 4),
        (0x11d48, 0, 1), (0x11d1a, 0, 1),
    ):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1d268, 0x1a552, count=3_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1a552
    for address, value, size in (
        (0x13e86, 1, 1), (0x1aea6, 4, 2), (0x18894, 0, 2),
        (0x1d208, 13, 2), (0x1a416, 0x197c0, 4), (0x298a8, 0xf0, 2),
        (0x298ca, 0x29c92, 4), (0x13e88, 0x80000000, 4), (0x13e8c, 0xf1, 4),
    ):
        assert bytes(cpu.mem_read(address, size)) == value.to_bytes(size, "big")
    for channel, (source, size) in enumerate((
        (0x2ae4e, 32), (0x2ae70, 128), (0x2ad16, 32), (0x2ad16, 32),
    )):
        destination = 0x298d2 + channel * 0xa0
        assert bytes(cpu.mem_read(0x298b2 + channel * 4, 4)) == destination.to_bytes(4, "big")
        assert bytes(cpu.mem_read(destination, size)) == bytes(cpu.mem_read(source + 2, size))
    assert bytes(cpu.mem_read(0x29c92, 16)) == bytes(cpu.mem_read(0x2b864, 16))
    print("Verified Production label in three languages and return to mouse wait $1a552")


if __name__ == "__main__":
    main()
