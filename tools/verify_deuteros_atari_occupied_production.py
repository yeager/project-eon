"""Verify the bounded occupied Production label and first bay assignment."""
import argparse
import hashlib
import zipfile

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC,
)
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
            (0x16e40, 0x71100, 4), (0x178e4, 0x144cc, 4),
            (0x178d4, 0x178cc, 4), (0x178d8, 0x17854, 4),
            (0x178dc, 0x772f9, 4), (0x178e0, 0x71100, 4),
            (0x17904, 0x173d6, 4), (0x17908, 1, 4),
            (0x11d1e, 0x11dc6, 4), (0x11d2c, 0x11e0a, 4),
            (0x11dc6, 1, 2), (0x117c2, 0x41a6000600000000, 8),
            (0x79ffc, 0x11dc6, 4),
        ):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        name = []
        capturing = [False]

        def capture(machine, address, _size, _data):
            if address == 0x1cf0e:
                capturing[0] = True
            if capturing[0] and address == 0x17b64:
                name.append(machine.reg_read(UC_M68K_REG_D0) & 255)
            if address == 0x1cf14:
                capturing[0] = False

        hook = cpu.hook_add(UC_HOOK_CODE, capture)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x1cef0, 0x1cf52, count=3_000_000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x1cf52
        assert len(name) == 8
        assert hashlib.sha256(bytes(name)).hexdigest() == (
            "31bc767082fffe36923beb3eea3e996f1ae3993d8d637cf9296989806758ccd6"
        )
        cpu.hook_del(hook)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x1d1b2, 0x1cdb4, count=3_000_000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x1cdb4
        assert bytes(cpu.mem_read(0x11e0a, 2)) == b"\x00\x01"
        assert bytes(cpu.mem_read(0x11dc6, 2)) == b"\x00\x00"
        assert bytes(cpu.mem_read(0x117c8, 2)) == b"\x00\x03"
    print("Verified occupied Production name and first bay assignment in three languages")


if __name__ == "__main__":
    main()
