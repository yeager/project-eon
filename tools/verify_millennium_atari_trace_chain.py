"""Verify the bounded Millennium Atari trace chain using original CPU code.

The test supplies 68000 trace exception frames explicitly. The source handler
and each decoded branch execute in Unicorn. No game files are written.
"""

import argparse
import hashlib
from zipfile import ZipFile

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A0, UC_M68K_REG_A7,
    UC_M68K_REG_PC, UC_M68K_REG_SR,
)

from analyze_atari_st_prg import fat12_member


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive")
    args = parser.parse_args()
    with ZipFile(args.archive) as archive:
        if len(archive.infolist()) != 1:
            raise SystemExit("Expected one Atari disk")
        disk = archive.read(archive.namelist()[0])
    module = fat12_member(disk, "MILL22A.INF")
    if hashlib.sha256(module).hexdigest() != (
        "74d7d630779fd811aedcdbe31b14e54198eb9ffd673df512dd70b6165c4a37b6"
    ):
        raise SystemExit("MILL22A.INF identity mismatch")

    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0x2a500, module)

    def read(address, size=4):
        return int.from_bytes(cpu.mem_read(address, size), "big")

    def write(address, value, size=4):
        cpu.mem_write(address, value.to_bytes(size, "big"))

    # Start at the first trace return after the callback's encrypted long
    # was decoded. The handler restores that long before decoding the target.
    cipher = read(0x2abe4)
    key = (~read(0x2abe0)) & 0xffffffff
    write(0x2ab94, 0x2abe4)
    write(0x2ab98, cipher)
    write(0x2abe4, cipher ^ (((key << 16) | (key >> 16)) & 0xffffffff))
    pc = 0x2abf4
    for step in range(29):
        # RTE is handled by the harness. The actual handler executes through
        # its register restore, with a six-byte 68000 exception frame.
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
        write(0xf57f0, 0x2700, 2)
        write(0xf57f2, pc)
        cpu.emu_start(0x2ac92, 0x2acbc, count=40)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x2acbc
        assert cpu.reg_read(UC_M68K_REG_A7) == 0xf57f0
        assert read(0x2ab94) == pc
        if step == 28:
            break
        assert read(pc, 2) == 0x6000
        cpu.reg_write(UC_M68K_REG_A7, 0xf57f6)
        cpu.emu_start(pc, 0, count=1)
        pc = cpu.reg_read(UC_M68K_REG_PC)

    assert pc == 0x2acbe
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "b6cfae1dd73302e2d2b6ca8bc20335887001d9ec9c6cc778bc65a1101804bfbe"
    )
    assert hashlib.sha256(cpu.mem_read(0x2ab98, 4)).hexdigest() == (
        "22e26f32b8f4905b690ef5536a353e9bbdeba2ca34f073c0df2156bad412325e"
    )
    # Supply a test reset vector. The native runtime preserves ownership
    # byte by byte when the original vector is unknown.
    write(4, 0x12345678)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f6)
    cpu.emu_start(pc, 0, count=1)
    pc = cpu.reg_read(UC_M68K_REG_PC)
    assert pc == 0x2acc8 and read(0x7c) == 0x12345678
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
    write(0xf57f0, 0x2700, 2)
    write(0xf57f2, pc)
    cpu.emu_start(0x2ac92, 0x2acbc, count=40)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x2acbc
    assert read(0x2ab94) == pc
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "44b0465f247302a36902878eb76729f5688d3a37184cb5080c7f9d4221a9cbbb"
    )
    lea_cipher = read(0x2ab98)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f6)
    cpu.emu_start(pc, 0, count=1)
    pc = cpu.reg_read(UC_M68K_REG_PC)
    assert pc == 0x2accc and cpu.reg_read(UC_M68K_REG_A0) == 0x2ace8
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
    write(0xf57f0, 0x2700, 2)
    write(0xf57f2, pc)
    cpu.emu_start(0x2ac92, 0x2acbc, count=40)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x2acbc
    assert read(0xf57e8) == 0x2ace8 and read(0x2acc8) == lea_cipher
    assert read(0x2ab94) == pc
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "23e3141170c981e1bb808a56f83af3216b0b064961811751fd42c088c278f03f"
    )
    from unicorn.m68k_const import UC_M68K_REG_A1
    cpu.emu_start(pc, 0, count=1)
    pc = cpu.reg_read(UC_M68K_REG_PC)
    assert pc == 0x2acd2 and cpu.reg_read(UC_M68K_REG_A1) == 8
    previous = read(0x2ab98)
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
    write(0xf57f0, 0x2700, 2)
    write(0xf57f2, pc)
    cpu.emu_start(0x2ac92, 0x2acbc, count=40)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x2acbc
    assert read(0xf57ec) == 8 and read(0x2accc) == previous
    assert read(0x2ab94) == pc and read(0x2ab98) == 0xb60d40b1
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "841287b8dc2372e64d7b4f70a5a12befa3d64e1a1112e3a92db886447e54a6fd"
    )
    cpu.emu_start(pc, 0, count=1)
    pc = cpu.reg_read(UC_M68K_REG_PC)
    from unicorn.m68k_const import UC_M68K_REG_A4
    assert pc == 0x2acd6 and cpu.reg_read(UC_M68K_REG_A4) == 0x2ab9c
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
    write(0xf57f0, 0x2700, 2)
    write(0xf57f2, pc)
    cpu.emu_start(0x2ac92, 0x2acbc, count=40)
    assert cpu.reg_read(UC_M68K_REG_A4) == 0x2ab9c
    assert read(0x2ab94) == pc
    # Inspect the stacked return destination after the handler.
    pc = read(0x2ab94)
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "88328163994d9a69e81ff5f49f5fd56de3cd1d9e38b8c8f77d8a5b02f1f20fd3"
    )
    from unicorn.m68k_const import UC_M68K_REG_D0
    assert pc == 0x2acd6
    assert hashlib.sha256(cpu.mem_read(0x2acd8, 4)).hexdigest() == (
        "eb29c0b3527e3776bfc40d6956aefb66c193969d5e07157aaa0c59204aee3c62"
    )
    previous_cipher = read(0x2ab98)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f6)
    cpu.emu_start(pc, 0, count=1)
    pc = cpu.reg_read(UC_M68K_REG_PC)
    assert pc == 0x2acd8 and cpu.reg_read(UC_M68K_REG_D0) == 7
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
    write(0xf57f0, 0x2700, 2)
    write(0xf57f2, pc)
    cpu.emu_start(0x2ac92, 0x2acbc, count=40)
    assert read(0xf57e4) == 7 and read(0x2acd6, 2) == previous_cipher >> 16
    assert read(0x2ab94) == pc
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "6302a58ccd51bff411d5949b0ae81b419dcb96a8f08bdbc1c05a700c63da88fc"
    )
    from unicorn.m68k_const import UC_M68K_REG_D1
    for expected_pc, d1, a0 in (
        (0x2acd8, 0, 0x2ace8),
        (0x2acda, 0x6c6, 0x2acea),
        (0x2acdc, 0x2b262, 0x2acea),
    ):
        assert pc == expected_pc
        cpu.reg_write(UC_M68K_REG_A7, 0xf57f6)
        cpu.emu_start(pc, 0, count=1)
        pc = cpu.reg_read(UC_M68K_REG_PC)
        assert cpu.reg_read(UC_M68K_REG_D1) == d1
        assert cpu.reg_read(UC_M68K_REG_A0) == a0
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
        write(0xf57f0, 0x2700, 2)
        write(0xf57f2, pc)
        cpu.emu_start(0x2ac92, 0x2acbc, count=40)
        assert read(0xf57e4) == 7 and read(0xf57e8) == a0 and read(0xf57ec) == 8
    assert pc == 0x2acde
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "344951c41bc30cc2c9873168d42c8edefeb60f8d403a10871448454c0d85251e"
    )
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f6)
    cpu.emu_start(pc, 0, count=1)
    pc = cpu.reg_read(UC_M68K_REG_PC)
    assert pc == 0x2ace0 and read(8) == 0x2b262
    assert cpu.reg_read(UC_M68K_REG_A1) == 12
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
    write(0xf57f0, 0x2700, 2)
    write(0xf57f2, pc)
    cpu.emu_start(0x2ac92, 0x2acbc, count=40)
    assert read(0xf57ec) == 12 and read(0x2ab94) == pc
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "9ebad37de8d8528138e6157ed1189ffd07350a98217faa97a2116bbdc225ba79"
    )
    from unicorn.m68k_const import UC_M68K_REG_D0, UC_M68K_REG_D1, UC_M68K_REG_A1
    expected = [read(0x2ace8 + i * 2, 2) + 0x2ab9c for i in range(8)]
    for step in range(36):
        if step == 34:
            assert pc == 0x2acde and cpu.reg_read(UC_M68K_REG_D1) == 0x2ac92
        cpu.reg_write(UC_M68K_REG_A7, 0xf57f6)
        cpu.emu_start(pc, 0, count=1)
        pc = cpu.reg_read(UC_M68K_REG_PC)
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
        write(0xf57f0, 0x2700, 2)
        write(0xf57f2, pc)
        cpu.emu_start(0x2ac92, 0x2acbc, count=40)
    assert pc == 0x2ace4 and cpu.reg_read(UC_M68K_REG_A1) == 0x28
    assert cpu.reg_read(UC_M68K_REG_A0) == 0x2acf8
    assert cpu.reg_read(UC_M68K_REG_D0) == 0xffff
    assert cpu.reg_read(UC_M68K_REG_D1) == expected[7]
    assert [read(8 + i * 4) for i in range(8)] == expected
    assert read(0x24) == 0x2ac92
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "7253dc34e10ccc9570456553e51e929f7c78f23c05afac503ce7f642bf3d3ef8"
    )
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f6)
    cpu.emu_start(pc, 0, count=1)
    pc = cpu.reg_read(UC_M68K_REG_PC)
    assert pc == 0x2acf8
    cpu.reg_write(UC_M68K_REG_SR, 0x2700)
    cpu.reg_write(UC_M68K_REG_A7, 0xf57f0)
    write(0xf57f0, 0x2700, 2)
    write(0xf57f2, pc)
    cpu.emu_start(0x2ac92, 0x2acbc, count=40)
    assert read(0x2ab94) == pc and read(0xf57ec) == 0x28
    assert hashlib.sha256(cpu.mem_read(pc, 4)).hexdigest() == (
        "9a76f40c074a233751d636bca7962ed44fc8556a74d1080304d1f0cf18e46803"
    )
    print("Verified Millennium Atari trace branches, eight table stores and table return")


if __name__ == "__main__":
    main()
