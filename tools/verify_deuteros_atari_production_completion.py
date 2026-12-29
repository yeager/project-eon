"""Verify first Production completion and its sound on the original CPU."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A1, UC_M68K_REG_A5,
    UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_D1, UC_M68K_REG_PC,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    intro = bytes(intro_from_archive(parser.parse_args().disk1))
    for address, size, digest in (
        (0x1d20a, 0x50, "499be20871d0ea635e66f9dc0af7356e4bd556a984db303295b3926161419dde"),
        (0x29fe2, 0x194, "173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740"),
        (0x2a936, 16, "0b9019436ed3e7b1df51bfcea375f079a1ac85adb13bb540c1dbb7ec63d91e5e"),
        (0x1b0c4, 0x66, "c7ee890db29217663664b1dc1a06459c2de7b5278f1f62519b729685fcdd3ba2"),
        (0x1c466, 0x44, "c36182aa3427accdcebb1c5beacebdadc8a800287b750426fde1989014bb8d13"),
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

    def trap(m, address, _size, _data):
        if bytes(m.mem_read(address, 2)) == b"\x4e\x4e":
            m.reg_write(UC_M68K_REG_PC, address+2)

    cpu.hook_add(UC_HOOK_CODE, trap, begin=0x2a100, end=0x2a180)

    def call(address):
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        write(0x79ffc, 0x90000, 4)
        cpu.emu_start(address, 0x90000, count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000

    for address, value, size in (
        (0x29f12, 0x2a866, 4), (0x1d208, 6, 2), (0x1aea6, 4, 2),
        (0x11d1e, 0x11dc6, 4), (0x11dc6, 1, 2),
        (0x11dc8, 0x0102, 2), (0x11dca, 0x4040, 2),
        (0x117c2, 0x41a6130600000000, 8),
    ):
        write(address, value, size)
    cpu.reg_write(UC_M68K_REG_D0, 6)
    cpu.reg_write(UC_M68K_REG_D1, 1)
    call(0x29fe2)
    expected = bytearray(cpu.mem_read(0x298a8, 0x500))

    def expected_write(address, data):
        start = address-0x298a8
        expected[start:start+len(data)] = data

    expected_write(0x298a8, (0xf0).to_bytes(2, "big"))
    expected_write(0x298ca, (0x29c92).to_bytes(4, "big"))
    expected_write(0x29c92, bytes(cpu.mem_read(0x2b864, 18)))
    for ch, (address, size) in enumerate(((0x2ae4e, 36), (0x2ae70, 132),
                                          (0x2ad16, 36), (0x2ad16, 36))):
        dest = 0x298d2+ch*0xa0
        expected_write(0x298b2+ch*4, dest.to_bytes(4, "big"))
        expected_write(dest, bytes(cpu.mem_read(address+2, size-2)))

    for _ in range(235):
        cpu.reg_write(UC_M68K_REG_A0, 0x11dc6)
        cpu.reg_write(UC_M68K_REG_A1, 0x11d84)
        call(0x1b452)
    assert (read(0x11dc6, 2), read(0x11dc8, 2), read(0x11dcb, 1)) == (1, 0, 0)
    assert (read(0x117c5, 1), read(0x1d208, 2), read(0x18894, 2)) == (5, 13, 0)
    actual=bytes(cpu.mem_read(0x298a8, 0x500))
    assert actual == expected, [hex(0x298a8+i) for i in range(len(expected))
                                if actual[i]!=expected[i]][:40]
    # A returned team can start another order with status 5 and assignment 1.
    # $1af84 decrements its status again when $1b452 completes the order.
    write(0x11dc8, 0x0102, 2)
    write(0x11dca, 0x4040, 2)
    write(0x117c8, 1, 2)
    write(0x1d208, 6, 2)
    for _ in range(235):
        cpu.reg_write(UC_M68K_REG_A0, 0x11dc6)
        cpu.reg_write(UC_M68K_REG_A1, 0x11d84)
        call(0x1b452)
    assert (read(0x11dc6, 2), read(0x11dc8, 2), read(0x117c5, 1),
            read(0x117c8, 2)) == (1, 0, 4, 1)
    write(0x11dc8, 0x0102, 2)
    write(0x11dca, 0x4040, 2)
    write(0x1d208, 6, 2)
    for _ in range(235):
        cpu.reg_write(UC_M68K_REG_A0, 0x11dc6)
        cpu.reg_write(UC_M68K_REG_A1, 0x11d84)
        call(0x1b452)
    assert (read(0x11dc6, 2), read(0x11dc8, 2), read(0x117c5, 1),
            read(0x117c8, 2)) == (1, 0, 3, 1)
    # $1b0c4 adds newly trained personnel to the existing first team.
    write(0x117c4, 19, 1)
    cpu.reg_write(UC_M68K_REG_A0, 0x11d54)
    cpu.reg_write(UC_M68K_REG_A5, 0x1e685)
    cpu.reg_write(UC_M68K_REG_D0, 1)
    cpu.emu_start(0x1b0c4, 0x1b12a, count=1000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1b12a
    assert (read(0x11dc6, 2), read(0x117c4, 1), read(0x117c5, 1),
            read(0x117c8, 2)) == (1, 20, 3, 1)
    # $1c466 returns one queued Production trainee before the timer starts.
    # The source redraw service is independent of the queue mutation.
    def skip_redraw(m, _address, _size, _data):
        sp = m.reg_read(UC_M68K_REG_A7)
        target = int.from_bytes(m.mem_read(sp, 4), "big")
        m.reg_write(UC_M68K_REG_A7, sp+4)
        m.reg_write(UC_M68K_REG_PC, target)

    cpu.hook_add(UC_HOOK_CODE, skip_redraw, begin=0x1c3a4, end=0x1c3a4)
    for timer, queued, pool, expected in (
        (0, 1, 5999, (0, 6000)), (0, 3, 5997, (2, 5998)),
        (1, 1, 5999, (1, 5999)), (0, 0, 6000, (0, 6000)),
    ):
        write(0x11d66, timer, 2)
        write(0x11d5c, queued, 2)
        write(0x11d54, pool, 4)
        write(0x17fce, 0, 2)
        call(0x1c466)
        assert (read(0x11d5c, 2), read(0x11d54, 4)) == expected
    print("Verified Production completions, sound 13 and training returns")


if __name__ == "__main__":
    main()
