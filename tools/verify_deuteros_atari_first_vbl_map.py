#!/usr/bin/env python3
"""Verify first-VBL map generation with the pinned Atari source."""
import argparse
import json
import zipfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive
from verify_deuteros_atari_startup_first_map_block import digest, physical_range


def verify(path):
    intro = intro_from_archive(path)
    with zipfile.ZipFile(path) as archive:
        disk = archive.read(archive.namelist()[0])
    catalog = Path(__file__).resolve().parents[1] / "docs" / "game-text-map.json"
    entries = json.loads(catalog.read_text(encoding="utf-8"))["entries"]
    credits = [entry for entry in entries if entry["id"].startswith("deuteros.atari.start.credit-")]
    assert len(credits) == 6
    for entry in credits:
        assert digest(disk) == entry["source_sha256"]
        start, size = entry["source_offset"], entry["source_size"]
        assert disk[start:start + size] == entry["original_text"].encode("ascii")
    menu = physical_range(disk, 0x10e00, 0x5200)
    boards = (
        "85907293d8168ebac8d4b06e52a129c982e603033c57afbbde05e4080319d4ca",
        "633289734392118652c9630c2fabc027e90635481acb19b6165e3b7914ab447c",
        "3a7a981085c0f30b7e272ceaf5383688bfae16584c4704a7378f6b71ddf32737",
    )
    tiles = (
        "091abd3506b245e36d6c797fecff46484e9d570040e7b25a8912342915969bf9",
        "4a895088a97c167c05f8de63eb5b6d8b5cb682268c5ef3d067ccabc7f076f060",
        "6aea90fb5259f71e4a437b3d2855f179dff9169ba97aed0593f82e8a71c35eb0",
    )
    for selection in range(3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, bytes(intro))
        if selection:
            start = (selection - 1) * 0x2880
            cpu.mem_write(0x144cc, bytes(menu[start:start + 0x2880]))
        for address, value, size in (
            (0x25e4, 0, 4), (0x18850, 4, 4), (0x1e89a, 0x80000, 4),
            (0x16e3c, 0x71100, 4), (0x16e40, 0x71100, 4),
        ):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        for start, stop in ((0x171e4, 0x171f0), (0x18e6e, 0x18e82), (0x18eaa, 0x18f2c)):
            cpu.emu_start(start, stop, count=100)
            assert cpu.reg_read(UC_M68K_REG_PC) == stop
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.emu_start(0x26466, 0x264d8, count=100000000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x264d8
        assert digest(cpu.mem_read(0x13f8c, 236)) == boards[selection]
        assert digest(cpu.mem_read(0x140a2, 160)) == tiles[selection]
        assert int.from_bytes(cpu.mem_read(0x17064, 2), "big") == (0x7930, 0xde1d, 0x46be)[selection]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(parser.parse_args().disk1)
    print("Atari first-VBL map source check passed")
