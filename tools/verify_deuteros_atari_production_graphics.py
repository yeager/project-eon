"""Verify the first two Production graphics resources against the source CPU."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_D1, UC_M68K_REG_PC
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    args = parser.parse_args()
    intro = intro_from_archive(args.disk1)
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro))
    cpu.mem_write(0x16e40, (0x71100).to_bytes(4, "big"))
    touched = set()

    def write_hook(_cpu, _access, address, size, _value, _data):
        touched.update(range(address, address + size))

    cpu.hook_add(UC_HOOK_MEM_WRITE, write_hook, begin=0x69400, end=0x78dff)
    for index in (0x1c, 0x1d):
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
        cpu.reg_write(UC_M68K_REG_D0, index)
        cpu.emu_start(0x2cb88, 0x90000, count=3_000_000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    assert len(touched) == 22568
    pixels = bytes(cpu.mem_read(address, 1)[0] for address in sorted(touched))
    assert hashlib.sha256(pixels).hexdigest() == (
        "a72cc91737311236f4a95116421fc21bd8ef9f615a5c6ea0b9cb24b88ac2ac4e"
    )
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
    cpu.reg_write(UC_M68K_REG_D0, 0x2d)
    cpu.reg_write(UC_M68K_REG_D1, 0x15a3)
    cpu.emu_start(0x2ca8e, 0x90000, count=3_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    for index in (0x3e, 0x3c):
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
        cpu.reg_write(UC_M68K_REG_D0, index)
        cpu.emu_start(0x2cb88, 0x90000, count=3_000_000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
    # Execute the source's empty-record branch, including its descriptor
    # rewrite and the final $44 call.
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.reg_write(UC_M68K_REG_D1, 4)
    cpu.emu_start(0x1cebc, 0x1cedc, count=3_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1cedc
    assert int.from_bytes(cpu.mem_read(0x2c5d8, 2), "big") == 0x72
    assert len(touched) == 23904
    pixels = bytes(cpu.mem_read(address, 1)[0] for address in sorted(touched))
    assert hashlib.sha256(pixels).hexdigest() == (
        "e0cae391523c36e4bab57d001cea2d60d5b02ebea80de930f140d00744ebe426"
    )
    print("Verified Production graphics prefix")


if __name__ == "__main__":
    main()
