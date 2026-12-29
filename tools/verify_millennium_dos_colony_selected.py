"""Verify selected-colony instruction boundaries with isolated x86 CPU inputs."""

import argparse
import hashlib
from zipfile import ZipFile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (
    UC_X86_REG_AX, UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_DX,
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive")
    args = parser.parse_args()
    with ZipFile(args.archive) as archive:
        member = next(n for n in archive.namelist() if n.lower().endswith("/2200ad.exe"))
        image = archive.read(member)
    if len(image) != 54391 or hashlib.sha256(image).hexdigest() != (
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
    ):
        raise SystemExit("English executable identity mismatch")
    verify(image)


def verify(image):
    def machine():
        cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        cpu.mem_map(0, 0x10000)
        cpu.mem_write(0x100, image)
        cpu.reg_write(UC_X86_REG_SS, 0)
        cpu.reg_write(UC_X86_REG_SP, 0xf000)
        return cpu

    def word(cpu, at):
        return int.from_bytes(cpu.mem_read(at, 2), "little")

    for index in range(1, 27):
        record = 0xc000 + 0x40 * index
        cpu = machine()
        cpu.mem_write(0x6e93, bytes([index - 1]))
        cpu.mem_write(0x27c4 + 2 * index, record.to_bytes(2, "little"))
        stopped = []

        def select_hook(cpu, address, size, _):
            if address == 0x723b:
                stopped.append(address)
                cpu.emu_stop()

        cpu.hook_add(UC_HOOK_CODE, select_hook)
        cpu.emu_start(0x7221, 0x7300, count=40)
        assert stopped == [0x723b]
        assert cpu.mem_read(0xda1f, 1)[0] == index and word(cpu, 0xda20) == record

        cpu = machine()
        cpu.mem_write(0xda1f, bytes([index]))
        cpu.mem_write(0x27c4 + 2 * index, record.to_bytes(2, "little"))
        cpu.mem_write(record + 2, b"\x11\x00")
        cpu.mem_write(record + 0x24, b"\x00")
        cpu.mem_write(record + 0x10, b"\x32\x00")
        calls = []

        def panel_hook(cpu, address, size, _):
            if address == 0x666:
                sp = cpu.reg_read(UC_X86_REG_SP)
                calls.append(word(cpu, sp))
                cpu.reg_write(UC_X86_REG_SP, sp + 2)
                cpu.reg_write(UC_X86_REG_AX, 0)
                cpu.emu_stop()
            elif address == 0x5ac4:
                assert cpu.reg_read(UC_X86_REG_AX) == 0
                assert cpu.reg_read(UC_X86_REG_DX) & 255 == 2
                assert word(cpu, 0xda20) == record and word(cpu, 0xda2e) == 0x11
                calls.append("geometry")
                cpu.emu_stop()

        cpu.hook_add(UC_HOOK_CODE, panel_hook)
        ip = 0x7d60
        for _ in range(4):
            cpu.emu_start(ip, 0x7e60, count=100)
            if calls and calls[-1] == "geometry":
                break
            ip = calls[-1]
        assert calls[-1] == "geometry"

    for flag in (0, 1):
        cpu = machine()
        cpu.mem_write(0xda20, b"\x00\xc0")
        cpu.mem_write(0xc002, b"\x11\x00")
        cpu.mem_write(0xc024, bytes([flag]))
        reached = []

        def return_hook(cpu, address, size, _):
            if address in (0x7771, 0x777a):
                reached.append(address)
                cpu.emu_stop()

        cpu.hook_add(UC_HOOK_CODE, return_hook)
        cpu.emu_start(0x7753, 0x778a, count=40)
        assert reached == [0x7771 if flag else 0x777a]
        assert cpu.mem_read(0xda09, 1) == b"\x00"
        assert cpu.mem_read(0xda39, 1) == b"\x11"
        if flag:
            assert cpu.mem_read(0x75a8, 1) == b"\x00"
    print("26 selected-record and 2 panel-return CPU cases passed")


if __name__ == "__main__":
    main()
