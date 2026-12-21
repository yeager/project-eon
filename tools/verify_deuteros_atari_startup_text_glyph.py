"""Compare the bounded native glyph projection with the original 68000 path."""
import argparse
import hashlib
import struct
import subprocess

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--disk", required=True)
    parser.add_argument("--native", required=True)
    args = parser.parse_args()
    intro = bytes(intro_from_archive(args.disk))
    native = subprocess.run([args.native], input=intro, capture_output=True, check=True)
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, intro)

    def put(address, value):
        cpu.mem_write(address, struct.pack(">I", value))

    def get(address):
        return int.from_bytes(cpu.mem_read(address, 4), "big")

    writes = []

    def on_write(_cpu, _access, address, size, value, _data):
        if 0x71100 <= address < 0x78e00:
            if size != 1:
                raise AssertionError("unexpected screen write width")
            writes.append((address, value & 0xff))

    cpu.hook_add(UC_HOOK_MEM_WRITE, on_write)
    put(0x16e40, 0x71100)
    cpu.mem_write(0x178f4, b"\0")
    cpu.mem_write(0x178f6, b"\0")
    put(0x17904, 0x173d6)
    put(0x17908, 1)
    transcript = bytearray()
    for character in range(0x20, 0x80):
        for parity in range(2):
            for color in (0, 1, 7, 15):
                put(0x178d4, 0x17854 + color * 8)
                put(0x178d8, 0x17854 + (15 - color) * 8)
                put(0x178dc, 0x71100 + 320 + parity)
                put(0x7f000, 0x90000)
                cpu.reg_write(UC_M68K_REG_SR, 0x2700)
                cpu.reg_write(UC_M68K_REG_A7, 0x7f000)
                cpu.reg_write(UC_M68K_REG_D0, character)
                writes.clear()
                cpu.emu_start(0x17ba0, 0x90000, count=2000)
                if len(writes) != 32:
                    raise AssertionError(f"unexpected write count {len(writes)}")
                for address, value in writes:
                    transcript.extend(struct.pack(">IB", address, value))
                transcript.extend(struct.pack(">I", get(0x178dc)))
    expected = hashlib.sha256(transcript).hexdigest()
    actual = native.stdout.decode().strip()
    if actual != expected:
        raise AssertionError(f"native {actual} differs from source {expected}")
    print(f"768 source glyph cases matched, SHA-256 {expected}")


if __name__ == "__main__":
    main()
