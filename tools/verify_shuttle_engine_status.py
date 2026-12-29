#!/usr/bin/env python3
"""Verify shuttle status selection and drawing using the original 68000 code."""
import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

parser = argparse.ArgumentParser()
parser.add_argument("disk1")
data = read_adf(parser.parse_args().disk1)
stage = data[0x5b000:]
assert hashlib.sha256(stage[0x306ee:0x3071e]).hexdigest() == "080dadd7cae43360bf5c33c64b32934c5c37ca581eb440017a0ef0ceae741040"
for base, prefix, source, prefix_source, prefix_size in (
    (0x1c482,0x1d39f,0x7843f,0x7839f,19),
    (0x13400,0x1d490,0x144ba,0x1440e,21),
    (0x15c80,0x1d4df,0x16d84,0x16cdd,20),
):
    for flags,index in ((0,0xcd),(1,0xce),(0x40,0xcf),(0x80,0x30),(0xc0,0x30)):
        cpu=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0,0x100000)
        cpu.mem_write(0,stage)
        if base != 0x1c482:
            cpu.mem_write(0x1c482,data[base:base+0x2880])
        cpu.mem_write(prefix,data[prefix_source:prefix_source+prefix_size])
        cpu.mem_write(0x90000,bytes([0xa5])*0x7d00)
        for at,val,n in ((0x1f168,0x90000,4),(0x1f974,0x90a0a,4),(0x1f98c,1,1),
                         (0x1f98e,0,1),(0x1f99c,0x1f46e,4),(0x1f9a0,1,4),
                         (0x1f96c,0x1f8f4,4),(0x1f970,0x1f8ec,4),(0x1f97c,0x1c482,4),
                         (0x1a37d,flags,1)):
            cpu.mem_write(at,val.to_bytes(n,"big"))
        cpu.mem_write(0xafff8,prefix.to_bytes(4,"big"))
        cpu.reg_write(UC_M68K_REG_A7,0xafff8)
        cpu.reg_write(UC_M68K_REG_A0,0x1a376)
        calls=[]; glyphs=[]
        def hook(uc,at,_size,_data):
            if at==0x1fbce: calls.append(uc.reg_read(UC_M68K_REG_D0)&0xffff)
            if at==0x1fbe6:
                glyphs.append((uc.reg_read(UC_M68K_REG_D0)&255,
                    int.from_bytes(uc.mem_read(0x1f974,4),"big"),
                    int.from_bytes(uc.mem_read(0x1f96c,4),"big")))
        cpu.hook_add(UC_HOOK_CODE,hook)
        cpu.emu_start(0x306ee,0x30720,count=100000)
        assert cpu.reg_read(UC_M68K_REG_PC)==0x30720 and calls==[index]
        assert glyphs and glyphs[0][1:]==(0x90be2,0x1f93c)
        assert int.from_bytes(cpu.mem_read(0x1f974,4),"big")==glyphs[-1][1]+1, (hex(base),flags,hex(int.from_bytes(cpu.mem_read(0x1f974,4),"big")),glyphs[-1])
        if index==0xcd:
            assert glyphs[-1][2]==0x1f95c
            for ch,pos,fg in glyphs:
                for y in range(8):
                    bits=stage[0x1f46e+(ch-0x20)*8+y]
                    for p in range(4):
                        color=cpu.mem_read(fg+p*2+1,1)[0]
                        assert cpu.mem_read(pos+y*40+p*0x1f40,1)[0] == ((0xa5 & (~bits & 255)) | (color & bits))
print("PASS: shuttle engine status selection, localized streams and planar drawing")
