"""Verify the initial Production record marker against the original CPU."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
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
    # First use a nonzero background to distinguish transparency from
    # opaque glyph drawing.
    for row in range(8):
        for plane in range(4):
            cpu.mem_write(0x71e09 + row*160 + plane*2, b"\xa5")
    fields = ((0x11d1e, 0x11dc6, 4), (0x16e40, 0x71100, 4),
              (0x11dc6, 0, 4), (0x178d4, 0x178cc, 4),
              (0x178d8, 0x17854, 4), (0x178f4, 0, 1),
              (0x178f6, 0, 1), (0x17904, 0x173d6, 4),
              (0x17908, 1, 4), (0x79ffc, 0x90000, 4))
    for address, value, size in fields:
        cpu.mem_write(address, value.to_bytes(size, "big"))
    sound_calls = []
    cpu.hook_add(UC_HOOK_CODE, lambda *_: sound_calls.append(True),
                 begin=0x29fe2, end=0x29fe2)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1cdf6, 0x1ce2e, count=1_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1ce2e
    assert not sound_calls
    assert bytes(cpu.mem_read(0x178f4, 1)) == b"\x01"
    assert bytes(cpu.mem_read(0x178d4, 4)) == (0x178bc).to_bytes(4, "big")
    assert bytes(cpu.mem_read(0x178dc, 4)) == (0x71e10).to_bytes(4, "big")
    assert bytes(cpu.mem_read(0x17a54, 2)) == (0x2305).to_bytes(2, "big")
    pixels = b"".join(bytes(cpu.mem_read(0x71e09 + row*160 + plane*2, 1))
                      for row in range(8) for plane in range(4))
    assert hashlib.sha256(pixels).hexdigest() == (
        "9002d2565ca568a421663c27ec2cab540805c723e29f026995d024e41c057d0f")
    print("Verified transparent Production record marker through $1ce2e")


if __name__ == "__main__":
    main()
