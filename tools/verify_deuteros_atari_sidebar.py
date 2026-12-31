#!/usr/bin/env python3
"""Verify the initial Advance Time hover and return using source 68000 code."""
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
    for language in range(3):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0xb000, bytes(intro))
        if language:
            start = (language - 1) * 0x2880
            cpu.mem_write(0x144cc, bytes(menu[start:start + 0x2880]))
        for address, value, size in (
            (0x178e4,0x144cc,4),(0x17904,0x173d6,4),(0x17908,1,4),
            (0x16e40,0x71100,4),(0x178f6,0,1),(0x79ffc,0x90000,4)):
            cpu.mem_write(address,value.to_bytes(size,"big"))
        cpu.reg_write(UC_M68K_REG_SR,0x2700)
        cpu.reg_write(UC_M68K_REG_A7,0x79ffc)
        cpu.reg_write(UC_M68K_REG_D0,0x153)
        def skip_sound_delay(machine,address,_size,_data):
            if address==0x17b90:
                machine.reg_write(UC_M68K_REG_PC,0x17b9a)
            elif address==0x17b86:
                machine.reg_write(UC_M68K_REG_PC,0x17b8c)
        cpu.hook_add(UC_HOOK_CODE,skip_sound_delay)
        cpu.emu_start(0x17b30,0x90000,count=3000000)
        assert cpu.reg_read(UC_M68K_REG_PC)==0x90000
        for address,value,size in (
            (0x17fc2,0,2),(0x17fc8,16,2),(0x17fce,0,2),(0x1a3f6,0,4),
            (0x1a416,0,4),(0x1a422,0,1),(0x2a49a,3,2),(0xb01a,0xb008,4),
            (0x298a6,0,1),(0x298a8,0xffff,2),(0x29f12,0x2a866,4),(0x29f94,0,1)):
            cpu.mem_write(address,value.to_bytes(size,"big"))
        def call(entry):
            cpu.reg_write(UC_M68K_REG_A7,0x79ffc)
            cpu.mem_write(0x79ffc,(0x90000).to_bytes(4,"big"))
            cpu.emu_start(entry,0x90000,count=1000000)
            assert cpu.reg_read(UC_M68K_REG_PC)==0x90000
        active_hashes=(
            "fda59fff1b66e65c59af3ecb346b585bd42b7e3eedc99448dc43e6cc75266234",
            "ba0d7b5cef6b085efd686f72b3b827c90b6718301e9ab91d16dd833d60cab25e",
            "bd6abcaea27453620260503797c6be1ee447a1c517f387a749c367d559e57dd1")
        idle_hashes=(
            "aec8fd9c397d12424be7e1ca2a909d290544b0e2a7388f76c7aa664553139e1b",
            "9f251c566cd52af577df2536b6ccea295f84059856ec2ce82dbc550c22f4f30c",
            "ae98542021a64822b71f4dc780fa5d0d18789a5947ec056c3d734f6c3c39696f")
        for x,y,action in ((0,16,26),(0,16,26),(320,96,0),(320,96,0)):
            cpu.mem_write(0x17fc2,x.to_bytes(2,"big"))
            cpu.mem_write(0x17fc8,y.to_bytes(2,"big"))
            call(0x1a424)
            assert int.from_bytes(cpu.mem_read(0x1a3f6,4),"big")==action
            assert digest(cpu.mem_read(0x71100,32000))==(
                active_hashes if action else idle_hashes)[language]
            assert int.from_bytes(cpu.mem_read(0x298a8,2),"big")==0xfb
            for dest,source in ((0x29b52,0x2b7ac),(0x29bf2,0x2b7ce)):
                assert cpu.mem_read(dest,34)==cpu.mem_read(source,34)
        # Clear bits of the right-sidebar mask select no action.
        assert int.from_bytes(cpu.mem_read(0xb01e,2),"big")==0xbc1
        for x,y,index in ((74,96,1),(0,120,4),(34,120,5),(0,184,12),(74,184,13)):
            cpu.mem_write(0x17fc2,x.to_bytes(2,"big"))
            cpu.mem_write(0x17fc8,y.to_bytes(2,"big"))
            call(0x1a424)
            assert int.from_bytes(cpu.mem_read(0x1a3f6,4),"big")==0
            assert int.from_bytes(cpu.mem_read(0x1a404,2),"big")==index
            assert int.from_bytes(cpu.mem_read(0x1a402,2),"big")==0
        # The source divides the right sidebar into rows starting at Y=88.
        for y,action,index in ((136,10,15),(143,10,15),(151,10,15),
                               (152,18,17),(160,18,17),(167,18,17),(168,0,0)):
            cpu.mem_write(0x17fc2,(0).to_bytes(2,"big"))
            cpu.mem_write(0x17fc8,y.to_bytes(2,"big"))
            call(0x1a424)
            assert int.from_bytes(cpu.mem_read(0x1a3f6,4),"big")==action
            assert int.from_bytes(cpu.mem_read(0x1a402,2),"big")==index
        print("Verified sidebar and return for language",language+1)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk1")
    verify(parser.parse_args().disk1)
