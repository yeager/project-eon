"""Verify bounded local Production progress against the original 68000."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A1,
    UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_D1, UC_M68K_REG_PC,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    intro = bytes(intro_from_archive(parser.parse_args().disk1))
    for address, size, digest in (
        (0x1b452, 0x140, "dbf424b5e19f61ebd0df19899651241ab06c6dd2b15c12597c090be6fb71095c"),
        (0x1cf64, 0x34, "26c9fcd51965823e63e670e8bf316ec7b1e74bcc000983aacd896893638c1557"),
    ):
        assert hashlib.sha256(intro[address-0xb000:address-0xb000+size]).hexdigest() == digest
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, intro)

    def read(address, size):
        return int.from_bytes(cpu.mem_read(address, size), "big")

    def write(address, value, size):
        cpu.mem_write(address, value.to_bytes(size, "big"))

    # Seed the owned first-order state with the strength obtained by
    # queuing twenty people. Time is accelerated by calling the source service.
    for address, value, size in (
        (0x11d1e, 0x11dc6, 4), (0x11dc6, 1, 2),
        (0x11dc8, 0x0102, 2), (0x11dca, 0x4040, 2),
        (0x117c2, 0x41a6130600000000, 8), (0x1aea6, 1, 2),
    ):
        write(address, value, size)
    stage, fraction = 1, 0x40
    for _ in range(200):
        cpu.reg_write(UC_M68K_REG_A0, 0x11dc6)
        cpu.reg_write(UC_M68K_REG_A1, 0x11d84)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        write(0x79ffc, 0x90000, 4)
        cpu.emu_start(0x1b452, 0x90000, count=10000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        fraction += ((19 << 1)*0x40)//0x321
        stage += fraction >> 8
        fraction &= 255
        assert (read(0x11dc8, 2), read(0x11dcb, 1)) == ((stage << 8)|2, fraction)
    assert stage == 3
    # Advance Time's sound replaces the mask left by the order sound.
    def trap(m, address, _size, _data):
        if bytes(m.mem_read(address, 2)) == b"\x4e\x4e":
            m.reg_write(UC_M68K_REG_PC, address+2)

    cpu.hook_add(UC_HOOK_CODE, trap, begin=0x2a100, end=0x2a180)
    write(0x29f12, 0x2a866, 4)
    write(0x298a6, 0, 1)
    write(0x29f94, 0, 1)
    for sound in (6, 0x17):
        cpu.reg_write(UC_M68K_REG_D0, sound)
        cpu.reg_write(UC_M68K_REG_D1, 1)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        write(0x79ffc, 0x90000, 4)
        cpu.emu_start(0x29fe2, 0x90000, count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        assert read(0x298a8, 2) == 0xe0, (sound, read(0x298a8, 2))
    for ch, source in ((4, 0x2b1f8), (5, 0x2b182)):
        dest=0x298d2+ch*0xa0
        assert read(0x298b2+ch*4, 4)==dest
        assert cpu.mem_read(dest, 34)==cpu.mem_read(source, 34)
    print("Verified 200 local Production progress services at strength 19")


if __name__ == "__main__":
    main()
