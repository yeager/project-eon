"""Verify the first Production order and bay transfer on the original CPU."""
import argparse
import hashlib

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    intro = bytes(intro_from_archive(parser.parse_args().disk1))
    for address, size, digest in (
        (0x1cfa0, 10, "7fd546ee9bbb8fad805730f4238b20089ade112824acbc89d61c47653748de60"),
        (0x1d142, 18, "4224cc527fef326cacfe9bc0b0798d99f3ec8c388e33f4a251b9362d9e1ccfac"),
        (0x1cf64, 0x34, "26c9fcd51965823e63e670e8bf316ec7b1e74bcc000983aacd896893638c1557"),
        (0x11e54, 0x50, "c296e735ba1610f54e5e7a676ed1c4c98d166a08c8789b7cbaee04b35983696d"),
    ):
        assert hashlib.sha256(intro[address-0xb000:address-0xb000+size]).hexdigest() == digest
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0xb000, intro)

    def read(address, size):
        return int.from_bytes(cpu.mem_read(address, size), "big")

    def write(address, value, size):
        cpu.mem_write(address, value.to_bytes(size, "big"))

    # Seed only the selection, available team and sufficient stock needed
    # by the source order handler. The project costs remain source data.
    for address, value, size in (
        (0x11d1e, 0x11dc6, 4), (0x11d16, 0x11d84, 4),
        (0x11e12, 2, 2), (0x11d84, 2, 2), (0x11dc6, 1, 2),
        (0x117c2, 0x41a6000000000000, 8), (0x1a404, 0, 2),
        (0x11d2c, 0x11e0a, 4),
    ):
        write(address, value, size)
    costs = [read(0x11e80+2*i, 2) for i in range(16)]
    for i, cost in enumerate(costs):
        write(0x11d86+2*i, cost+10, 2)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1cfaa, 0x1d154, count=1_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1d154
    assert [read(0x11d86+2*i, 2) for i in range(16)] == [10]*16
    assert (read(0x11dc6, 2), read(0x11dc8, 2), read(0x11dca, 2)) == (1, 0x0102, 0x4040)
    cpu.emu_start(0x1d1b2, 0x1d20a, count=1_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1d20a
    assert (read(0x11dc6, 2), read(0x11dc8, 2), read(0x11dca, 2)) == (0, 0x0100, 0x4040)
    assert (read(0x11e0a, 2), read(0x117c8, 2), read(0x11dec, 1)) == (1, 3, 1)
    # A returned team with status 4 can issue another order. Supply sufficient
    # stock again to isolate the source handler from world simulation.
    for address, value, size in (
        (0x11dc6, 1, 2), (0x11dc8, 0, 2), (0x11e0a, 0, 2),
        (0x117c5, 4, 1), (0x117c8, 1, 2), (0x11dec, 0, 1),
    ):
        write(address, value, size)
    for i, cost in enumerate(costs):
        write(0x11d86+2*i, cost+10, 2)
    cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
    cpu.emu_start(0x1cfaa, 0x1d154, count=1_000_000)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x1d154
    assert [read(0x11d86+2*i, 2) for i in range(16)] == [10]*16
    assert (read(0x11dc6, 2), read(0x11dc8, 2), read(0x117c5, 1),
            read(0x117c8, 2)) == (1, 0x0102, 4, 1)
    print("Verified Production orders, stock deduction and bay transfer")


if __name__ == "__main__":
    main()
