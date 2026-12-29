"""Verify the bounded completed Production-to-bay transfer on the 68000."""

import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC

from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    intro = bytes(intro_from_archive(parser.parse_args().disk1))
    for address, size, digest in (
        (0x1d1b2, 0x56, "90969bfff8044f71904a55fa5b3fdf6e7a1ec20c3f2404e971acde0f646d68c6"),
        (0x2833e, 0x5c, "5db98b2792654c05037547798c5dbb717490beda4b35aa27db092652aa2be937"),
        (0x1b240, 0x164, "c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099"),
    ):
        assert hashlib.sha256(intro[address-0xb000:address-0xb000+size]).hexdigest() == digest
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, intro)

    def write(address, value, size):
        cpu.mem_write(address, value.to_bytes(size, "big"))

    def read(address, size):
        return int.from_bytes(cpu.mem_read(address, size), "big")

    def stop_or_sound(machine, address, _size, _data):
        if address == 0x1cdb4:
            machine.emu_stop()
        elif address == 0x29fe2:
            sp = machine.reg_read(UC_M68K_REG_A7)
            target = int.from_bytes(machine.mem_read(sp, 4), "big")
            machine.reg_write(UC_M68K_REG_A7, sp+4)
            machine.reg_write(UC_M68K_REG_PC, target)

    hook = cpu.hook_add(UC_HOOK_CODE, stop_or_sound, begin=0x1cdb4, end=0x29fe2)

    def call(address):
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        write(0x79ffc, 0x90000, 4)
        cpu.emu_start(address, 0x90000, count=100000)

    for address, value, size in (
        (0x11d1e, 0x11dc6, 4), (0x11d2c, 0x11e0a, 4),
        (0x11dc6, 1, 2), (0x11dc8, 0, 2), (0x11e0a, 0, 8),
        (0x117c2, 0x41a6070500010000, 8), (0x11d48, 0, 1),
        (0x1aea6, 4, 2), (0x1d208, 13, 2), (0x18894, 0, 2),
    ):
        write(address, value, size)
    stock = bytes(cpu.mem_read(0x11d86, 32))
    call(0x1d1b2)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1cdb4
    assert read(0x11dc6, 2) == 0 and read(0x11e0a, 2) == 1
    assert read(0x11e0c, 6) == 0 and read(0x117c8, 2) == 3
    assert read(0x117c5, 1) == 5 and read(0x1d208, 2) == 13
    assert bytes(cpu.mem_read(0x11d86, 32)) == stock
    cpu.hook_del(hook)

    # One resource service is independent of the bay transfer.
    for address, value, size in (
        (0x11d81, 0x80, 1), (0x11d83, 0x80, 1), (0x11d6d, 1, 1),
        (0x11d6e, 1, 2), (0x11d70, 0x9000, 2), (0x11d86, 100, 2),
        (0x1165a, 0, 1),
    ):
        write(address, value, size)
    coefficient = read(0x14398, 1)
    call(0x1b240)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    assert read(0x11d86, 2) == 100+coefficient
    assert read(0x11e0a, 2) == 1 and read(0x117c8, 2) == 3
    print("Verified completed bay transfer and independent resource service")


if __name__ == "__main__":
    main()
