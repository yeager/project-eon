"""Verify the empty Production record's descriptor and cursor against the CPU."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    args = parser.parse_args()
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, bytes(intro_from_archive(args.disk1)))
    for address, value, size in (
        (0x16e40, 0x71100, 4), (0x11dc6, 0, 4), (0x178d4, 0x178bc, 4),
        (0x178d8, 0x17854, 4), (0x178dc, 0x72541, 4),
        (0x178f4, 0, 1), (0x178f6, 0, 1), (0x79ffc, 0x11dc6, 4),
    ):
        cpu.mem_write(address, value.to_bytes(size, "big"))
    touched = set()

    def write(_cpu, _access, address, size, _value, _data):
        touched.update(range(address, address + size))

    cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=0x71100, end=0x78dff)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1ce5c, 0x1cef0, count=3_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1cef0
    pixels = bytes(cpu.mem_read(a, 1)[0] for a in sorted(touched))
    assert len(touched) == 1536
    assert hashlib.sha256(pixels).hexdigest() == (
        "2d6d28f52a3f2c34e4fe960b78b3f1019da089328ec037612107754aebe07005")
    for address, value, size in (
        (0x178dc, 0x772f9, 4), (0x178d4, 0x178cc, 4),
        (0x178d8, 0x17854, 4), (0x17a54, 0x1f27, 2),
        (0x2c5d8, 0x00720004002c, 6), (0x2c046, 0x00108030, 4),
    ):
        assert bytes(cpu.mem_read(address, size)) == value.to_bytes(size, "big")
    print("Verified default Production panel through $1cef0")


if __name__ == "__main__":
    main()
