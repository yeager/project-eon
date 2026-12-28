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

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A7, UC_M68K_REG_D0,
    UC_M68K_REG_D1, UC_M68K_REG_D3, UC_M68K_REG_D7,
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
    # Supply a test header to verify the branch after the two draws.
    # The live host test separately checks the owned header and reachability.
    header = 0x80000

    def stop_at_branch(machine, address, _size, _data):
        if address in (0x301c0, 0x301fc):
            machine.emu_stop()

    cpu.hook_add(UC_HOOK_CODE, stop_at_branch)
    for flags in (0, 1, 2, 3, 4, 8, 12, 15):
        cpu.mem_write(header, bytes((0, 0, 0, flags)))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A0, header)
        cpu.reg_write(UC_M68K_REG_A7, 0xb0000)
        cpu.emu_start(0x301b2, 0, count=20)
        expected = 0x301c0 if flags & 12 else 0x301fc
        if cpu.reg_read(UC_M68K_REG_PC) != expected:
            raise AssertionError(f"Unexpected panel return for flags {flags:#x}")
    print("Verified Shuttle panel return for both branches")
    # Execute the caller with the new-shuttle flags used by the live path.
    # A0 and the record are supplied by the harness. The actual drawing
    # service must be called only for descriptor $2e in this case.
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, adf[0x5b000:])
    cpu.mem_write(0x1f168, DISPLAY.to_bytes(4, "big"))
    calls = []

    def observe_calls(machine, address, _size, _data):
        if address == 0x41bb4:
            calls.append(machine.reg_read(UC_M68K_REG_D0) & 0xffff)
        if address == 0x301b2:
            machine.emu_stop()

    hook = cpu.hook_add(UC_HOOK_CODE, observe_calls)
    record = 0x80000
    cpu.mem_write(record, bytes((0, 0, 0, 1, 0, 0x17)))
    cpu.reg_write(UC_M68K_REG_A0, record)
    cpu.reg_write(UC_M68K_REG_A7, 0xb0000)
    cpu.emu_start(0x3015e, 0, count=2_000_000)
    cpu.hook_del(hook)
    if cpu.reg_read(UC_M68K_REG_PC) != 0x301b2 or calls != [0x2e]:
        raise AssertionError(f"Unexpected new-shuttle drawing calls {calls} at {cpu.reg_read(UC_M68K_REG_PC):#x}")
    if cpu.reg_read(UC_M68K_REG_A0) != record:
        raise AssertionError("Shuttle caller did not restore its record pointer")
    cpu.emu_start(0x301b2, 0x3021a, count=20)
    if cpu.reg_read(UC_M68K_REG_PC) != 0x3021a:
        raise AssertionError("New-shuttle return did not reach its continuation")
    if (cpu.reg_read(UC_M68K_REG_D1) & 0xffff, cpu.reg_read(UC_M68K_REG_D3) & 0xffff,
            cpu.reg_read(UC_M68K_REG_D7)) != (0, 0x8100, 0):
        raise AssertionError("New-shuttle continuation registers differ")
    if hashlib.sha256(cpu.mem_read(0x301fc, 0x1e)).hexdigest() != (
            "0210986b0c713fc9fe3b90cbf8a4a20849d795c54d78e8c5de0613d085d0bc52"):
        raise AssertionError("New-shuttle continuation source differs")
    print("Verified new-shuttle conditional drawing and return")
    # Verify the conditional indicator caller's register arguments separately.
    # Stub only the draw call here; its pixel writes are verified above.
    for flags, expected in ((4, 0xa0), (7, 0xa1), (12, 0xa2)):
        calls = []
        graphics = []
        def capture_indicator(machine, address, _size, _data):
            if address == 0x41bb4:
                descriptor = machine.reg_read(UC_M68K_REG_D0) & 0xffff
                calls.append(descriptor)
                if descriptor == 0x6b:
                    graphics.append(int.from_bytes(machine.mem_read(0x41874, 2), "big"))
                sp = machine.reg_read(UC_M68K_REG_A7)
                ret = int.from_bytes(machine.mem_read(sp, 4), "big")
                machine.reg_write(UC_M68K_REG_A7, sp + 4)
                machine.reg_write(UC_M68K_REG_PC, ret)
            elif address == 0x30258:
                machine.emu_stop()
        cpu.mem_write(record, bytes((0, 0, 0, flags)))
        cpu.reg_write(UC_M68K_REG_A0, record)
        cpu.reg_write(UC_M68K_REG_A7, 0xb0000)
        hook = cpu.hook_add(UC_HOOK_CODE, capture_indicator)
        cpu.emu_start(0x301b2, 0, count=100)
        cpu.hook_del(hook)
        if calls != [0x6a, 0x6b] or graphics != [expected] or cpu.reg_read(UC_M68K_REG_A0) != record:
            raise AssertionError(f"Unexpected indicator calls {calls}, graphics {graphics} for {flags:#x}")
    print("Verified conditional indicator call arguments and restored record")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1", help="Original ADF or its ZIP")
    verify(read_adf(parser.parse_args().disk1))
