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
    cpu.mem_write(0x11d1e, (0x11dc6).to_bytes(4, "big"))
    cpu.mem_write(0x11dc6, bytes(2))
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1cdd2, 0x1cdf6, count=3_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1cdf6
    pixels = bytes(cpu.mem_read(address, 1)[0] for address in sorted(touched))
    assert len(touched) == 22800
    assert hashlib.sha256(pixels).hexdigest() == (
        "063dd22bd31590c4263204353c9f17daec8f4cf5a05e86e72933ea3a5bd74f0d")
    print("Verified Production graphics through $3e")


if __name__ == "__main__":
    main()
