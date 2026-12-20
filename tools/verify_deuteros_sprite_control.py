#!/usr/bin/env python3
"""Compare the compiled position calculation with a bounded Kickstart span.

Requires the optional unicorn Python package and a user-supplied ROM ZIP.
No game runs and no ROM bytes are written to disk.
"""

import argparse
import hashlib
import random
import struct
import subprocess
import zipfile

from unicorn import Uc, UcError, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000,
    UC_M68K_REG_A2, UC_M68K_REG_A3, UC_M68K_REG_A7,
    UC_M68K_REG_D2, UC_M68K_REG_D4, UC_M68K_REG_PC,
)

ROM_SHA256 = "ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53"
BODY_SHA256 = "1bc86b399a3835867696e20518c5eed99a0e89042e3b19c453361618768bcbf2"


def read_rom(path):
    with zipfile.ZipFile(path) as archive:
        for info in archive.infolist():
            if info.file_size == 262144:
                data = archive.read(info)
                if hashlib.sha256(data).hexdigest() == ROM_SHA256:
                    if hashlib.sha256(data[0xed90:0xed90 + 336]).hexdigest() != BODY_SHA256:
                        raise ValueError("MoveSprite body identity mismatch")
                    return data
    raise ValueError("Kickstart ROM identity mismatch")


def reference(rom, values):
    x, y, height, dx, dy, vy, mode, old = values
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0xfc0000, 0x40000)
    cpu.mem_write(0xfc0000, rom)
    cpu.mem_map(0x10000, 0x10000)
    def word(address, value):
        cpu.mem_write(address, struct.pack(">H", value))
    cpu.mem_write(0x12000, struct.pack(">I", 0x11000))
    word(0x12004, height)
    word(0x1301e, vy)
    word(0x13020, mode)
    word(0x1400c, dy)
    word(0x1400e, dx)
    word(0x11002, old)
    word(0x15032, y)
    for register, value in ((UC_M68K_REG_A2, 0x12000), (UC_M68K_REG_A3, 0x13000),
                            (UC_M68K_REG_A7, 0x15000), (UC_M68K_REG_D2, x),
                            (UC_M68K_REG_D4, 0x14000)):
        cpu.reg_write(register, value)
    try:
        cpu.emu_start(0xfcee02, 0xfceed0, count=200)
    except UcError as error:
        raise RuntimeError(f"Bounded reference stopped at {cpu.reg_read(UC_M68K_REG_PC):x}") from error
    return struct.unpack(">I", cpu.mem_read(0x11000, 4))[0]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--rom-zip", required=True)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--cases", type=int, default=1000)
    args = parser.parse_args()
    if not 1 <= args.cases <= 100000:
        parser.error("cases must be between 1 and 100000")
    rom = read_rom(args.rom_zip)
    random_source = random.Random(130013)
    cases = [tuple(random_source.randrange(65536) for _ in range(8))
             for _ in range(args.cases)]
    input_text = "".join(" ".join(f"{value:x}" for value in row) + "\n" for row in cases)
    result = subprocess.run([args.runner], input=input_text, text=True,
                            capture_output=True, check=True)
    actual = [int(line, 16) for line in result.stdout.splitlines()]
    if len(actual) != len(cases):
        raise ValueError("Native runner returned an unexpected number of results")
    for index, (values, native) in enumerate(zip(cases, actual)):
        expected = reference(rom, values)
        if native != expected:
            raise ValueError(f"Case {index}: native {native:08x}, ROM {expected:08x}, inputs {values}")
    print(f"Matched {len(cases)} bounded MoveSprite calculations")


if __name__ == "__main__":
    main()
