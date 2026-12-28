#!/usr/bin/env python3
"""Check source prelude pixels and VBL cursor relocation with original media."""
import argparse
import hashlib
import zipfile
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (
    UC_CPU_M68K_M68000, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR,
)
from verify_deuteros_atari_vbl_prefix import intro_from_archive


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify(path):
    intro = intro_from_archive(path)
    with zipfile.ZipFile(path) as archive:
        disk = archive.read(archive.namelist()[0])
    menu = bytearray()
    for track in range(0x10e00 // 0x1200, (0x10e00 + 0x5200 + 0x11ff) // 0x1200):
        offset = ((track % 80) * 2 + track // 80) * 0x1200
        menu.extend(disk[offset:offset + 0x1200])
    menu = menu[:0x5200]
    expected = (
        "aec8fd9c397d12424be7e1ca2a909d290544b0e2a7388f76c7aa664553139e1b",
        "9f251c566cd52af577df2536b6ccea295f84059856ec2ce82dbc550c22f4f30c",
        "ae98542021a64822b71f4dc780fa5d0d18789a5947ec056c3d734f6c3c39696f",
    )
    for language in range(3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, bytes(intro))
        if language:
            start = (language - 1) * 0x2880
            cpu.mem_write(0x144cc, bytes(menu[start:start + 0x2880]))
        for address, value, size in ((0x178e4, 0x144cc, 4), (0x17904, 0x173d6, 4),
                                      (0x17908, 1, 4), (0x16e40, 0x71100, 4),
                                      (0x178f6, 0, 1)):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        cpu.reg_write(UC_M68K_REG_SR, 0x2700)
        cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
        cpu.reg_write(UC_M68K_REG_D0, 0x153)
        cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))

        def skip_sound_delay(machine, address, _size, _data):
            if address == 0x17b90:
                machine.reg_write(UC_M68K_REG_PC, 0x17b9a)
            elif address == 0x17b86:
                machine.reg_write(UC_M68K_REG_PC, 0x17b8c)

        cpu.hook_add(UC_HOOK_CODE, skip_sound_delay)
        cpu.emu_start(0x17b30, 0x90000, count=3000000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000
        assert digest(cpu.mem_read(0x71100, 32000)) == expected[language]
        # Execute the actual save/draw and erase/draw routines at VBL.
        for address, value, size in ((0x2c056, 0x71100, 4), (0x17fd6, 0x18502, 4),
                                      (0x17fd3, 0, 2), (0x17fc2, 320, 2), (0x17fc8, 96, 2)):
            cpu.mem_write(address, value.to_bytes(size, "big"))

        def call(entry):
            cpu.reg_write(UC_M68K_REG_A7, 0x79ffc)
            cpu.mem_write(0x79ffc, (0x90000).to_bytes(4, "big"))
            cpu.emu_start(entry, 0x90000, count=100000)
            assert cpu.reg_read(UC_M68K_REG_PC) == 0x90000

        call(0x1859c)
        cpu.mem_write(0x17fc2, (400).to_bytes(2, "big"))
        cpu.mem_write(0x17fc8, (7).to_bytes(2, "big"))
        call(0x185da)
        call(0x1859c)
        assert bytes(cpu.mem_read(0x17fd3, 2)) == b"\x01\x00"
        assert int.from_bytes(cpu.mem_read(0x18604, 4), "big") == 0x71160
        moved_hashes = (
            "6b882e21e7d6b0c9160133eadd92d656a429ac77a20c871d4f402d5a90c2a1ce",
            "8d3f151ea18383a684cbe1b5a9b2c909dac714b4f0918a34fcd70be6850c234a",
            "b3507f0b1b8a59d7c49639a46d06ca73a2395a00fcdace2145b0427586a1f800",
        )
        assert digest(cpu.mem_read(0x71100, 32000)) == moved_hashes[language]
        assert digest(cpu.mem_read(0x183f8, 256)) == (
            "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1")
        # A map-area position takes the same null-action service branch.
        for address, value, size in ((0x17fce, 0, 2), (0x1a3f6, 0, 4), (0x2a49a, 3, 2)):
            cpu.mem_write(address, value.to_bytes(size, "big"))
        call(0x1a424)
        call(0x1bfc0)
        assert int.from_bytes(cpu.mem_read(0x2a498, 2), "big") == 3
        assert bytes(cpu.mem_read(0x1a3f6, 4)) == bytes(4)
        edge_hashes = (
            ("7330689671daf09f352a7d7473cb752c6054c50815d9b5936816f3e8b4d61d8b",
             "64fc0d3e19277176a5edaeeb36eba196e2f9bc4238440aa5216b94bb6e535930"),
            ("ff7100b07271b4369b452a6c759df1849f35e8f41543b7a02e104832025bb396",
             "ea19402956e7619f1d20949a0ce4fe6b6053031be4ddff33202cff0f242b4f36"),
            ("eedfb25f7d9cee3389b88b15f6ace3aedc6e73845678e6929b4afa7f628294fc",
             "37737df97bc17a7d15196e998709d748d063062e0519f13b859dead213438e18"),
        )
        for index,(x,y) in enumerate(((638,190),(0,7))):
            cpu.mem_write(0x17fc2,x.to_bytes(2,"big"))
            cpu.mem_write(0x17fc8,y.to_bytes(2,"big"))
            call(0x185da)
            call(0x1859c)
            assert digest(cpu.mem_read(0x71100,32000)) == edge_hashes[language][index]
    print("Atari foreground cursor source checks passed")


def verify_buttons_and_sidebar(path):
    intro = intro_from_archive(path)
    cases = ((0,7),(34,16),(32,32),(34,32),(80,78),(82,90),(112,191),
             (113,96),(302,185),(303,190),(638,190))
    for x,y in cases:
        for left in (0,1):
            cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
            cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
            cpu.mem_map(0,0x100000)
            cpu.mem_write(0xb000,bytes(intro))
            for address,value,size in (
                (0x17fc2,x,2),(0x17fc8,y,2),(0x17fce,left,2),
                (0x1a3f6,0,4),(0x1a402,0,2),(0x1a404,0x7777,2),
                (0x1a416,0,4),(0x1a422,0,1),(0x18b68,0,1),
                (0xb01a,0xb008,4),(0xb008,0x71,2),(0x2a49a,3,2),
                (0x79ffc,0x90000,4)):
                cpu.mem_write(address,value.to_bytes(size,"big"))
            cpu.reg_write(UC_M68K_REG_SR,0x2700)
            cpu.reg_write(UC_M68K_REG_A7,0x79ffc)
            def stop_action(machine,address,_size,_data):
                if address in (0x17b18,0x29fe2,0x1ac80,0x18582,0x1a524):
                    machine.emu_stop()
            cpu.hook_add(UC_HOOK_CODE,stop_action)
            cpu.emu_start(0x1a424,0x90000,count=3000)
            assert cpu.reg_read(UC_M68K_REG_PC)==0x90000,(x,y,left)
            def read(address,size):
                return int.from_bytes(cpu.mem_read(address,size),"big")
            assert read(0x2a498,2)==(4 if x<82 else 3)
            assert read(0x1a3f6,4)==0 and read(0x1a422,1)==0
            if x<82 and y>=16:
                assert read(0x1a404,2)==((y-16)//16)*2+int(x+15>=48)
                assert read(0x1a402,2)==0
            if left:
                assert read(0x1a41e,2)==x+15 and read(0x1a420,2)==y
                if x<82:
                    assert read(0x18894,2)==0 and read(0x1a406,4)==0
    # Active sidebar entries dispatch a separate text/sound service.
    cpu.mem_write(0x17fc2,(0).to_bytes(2,"big"))
    cpu.mem_write(0x17fc8,(16).to_bytes(2,"big"))
    cpu.mem_write(0x17fce,(0).to_bytes(2,"big"))
    cpu.reg_write(UC_M68K_REG_A7,0x79ffc)
    def stop_sidebar(machine,address,_size,_data):
        if address==0x1a5da:
            machine.emu_stop()
    cpu.hook_add(UC_HOOK_CODE,stop_sidebar)
    cpu.emu_start(0x1a424,0x90000,count=3000)
    assert cpu.reg_read(UC_M68K_REG_PC)==0x1a5da
    # The right button enters a separate screen-changing service.
    cpu.mem_write(0x17fce,(2).to_bytes(2,"big"))
    cpu.reg_write(UC_M68K_REG_A7,0x79ffc)
    cpu.emu_start(0x1a424,0x90000,count=3000)
    assert cpu.reg_read(UC_M68K_REG_PC)==0x1a524
    print("Atari sidebar and button source checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    path = parser.parse_args().disk1
    verify(path)
    verify_buttons_and_sidebar(path)
