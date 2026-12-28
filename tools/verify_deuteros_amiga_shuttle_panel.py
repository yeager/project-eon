#!/usr/bin/env python3
"""Verify the two Shuttle panel draws with the original 68000 routines.

Read a supplied ADF or ZIP in place. Unicorn is an optional dependency.
The display pointer and return stack are test allocations. This checks the
two drawing calls, not reachability of the Shuttle selection.
"""
import argparse
import hashlib
from pathlib import Path
import zipfile

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)

ADF_SHA256 = "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38"
STREAM_HASHES = (
    "99423289d513c88e0a12cf62862d9b1cd641c581df0c2df5bb2805c6adf8174e",
    "3b84b78dad2d7df922ceef9df05a9fc7b0edc7097cf78a96bcd3747f0b925c27",
)
DISPLAY = 0x90000
RETURN = 0xa0000


def read_adf(path):
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as archive:
            names = [name for name in archive.namelist() if name.lower().endswith(".adf")]
            if len(names) != 1:
                raise ValueError("Expected exactly one ADF in the ZIP")
            if archive.getinfo(names[0]).file_size != 901120:
                raise ValueError("Unexpected ADF size")
            data = archive.read(names[0])
    else:
        if Path(path).stat().st_size != 901120:
            raise ValueError("Unexpected ADF size")
        data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != ADF_SHA256:
        raise ValueError("ADF does not match the admitted original")
    return data


def verify(adf):
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    # The admitted executable and resource image have this contiguous
    # runtime mapping in the original ADF.
    cpu.mem_write(0, adf[0x5b000:])
    cpu.mem_write(0x1f168, DISPLAY.to_bytes(4, "big"))
    cpu.mem_write(DISPLAY, bytes([0xa5]) * 0x7d00)
    touched = set()

    def record(_cpu, _access, address, size, _value, _data):
        if DISPLAY <= address < DISPLAY + 0x7d00:
            touched.update(range(address - DISPLAY, address - DISPLAY + size))

    cpu.hook_add(UC_HOOK_MEM_WRITE, record)
    for (index, x, y, width, height), expected_hash in zip(
        ((0x2e, 10, 154, 4, 8), (0x2f, 8, 171, 8, 11)), STREAM_HASHES
    ):
        touched.clear()
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0xb0000)
        cpu.mem_write(0xb0000, RETURN.to_bytes(4, "big"))
        cpu.reg_write(UC_M68K_REG_D0, index)
        cpu.emu_start(0x41bb4, RETURN, count=2_000_000)
        if cpu.reg_read(UC_M68K_REG_PC) != RETURN:
            raise AssertionError("Drawing service did not return")
        expected = {
            plane * 0x1f40 + (y + row) * 40 + x * 2 + col
            for plane in range(4) for row in range(height) for col in range(width // 4 * 2)
        }
        if touched != expected:
            raise AssertionError(f"Unexpected write footprint for descriptor {index:#x}")
        pixels = bytearray()
        for word in range(width * height):
            if index == 0x2e:
                group = word % (width // 4)
                row = (word // (width // 4)) % height
                plane = word // (width // 4 * height)
            else:
                group = (word // 4) % (width // 4)
                row = word // width
                plane = word % 4
            at = DISPLAY + plane * 0x1f40 + (y + row) * 40 + x * 2 + group * 2
            pixels.extend(cpu.mem_read(at, 2))
        digest = hashlib.sha256(pixels).hexdigest()
        if digest != expected_hash:
            raise AssertionError(f"Unexpected source pixels for descriptor {index:#x}: {digest}")
        print(f"{index:#x} {len(touched)} bytes {digest}")
    words = [int.from_bytes(cpu.mem_read(at, 2), "big") for at in (0x410c8, 0x410ca, 0x410cc, 0x410ce)]
    if words != [8, 11, 1, 8]:
        raise AssertionError(f"Unexpected final drawing state: {words}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1", help="Original ADF or its ZIP")
    verify(read_adf(parser.parse_args().disk1))
