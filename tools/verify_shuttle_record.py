import argparse, hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *

parser=argparse.ArgumentParser(description='Verify bounded shuttle record prefix')
parser.add_argument('disk1', help='Original ADF or ZIP')
adf=read_adf(parser.parse_args().disk1)
stage=adf[0x6e000:0x6e000+0x6ca00]
assert hashlib.sha256(stage).hexdigest()=='48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03'
for word in (0,1,0x4000,0x8000,0xc123):
    cpu=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0,0x100000)
    cpu.mem_write(0x13000,stage)
    record=0x1a376
    cpu.mem_write(record+0x16,word.to_bytes(2,'big'))
    cpu.reg_write(UC_M68K_REG_A0,record)
    cpu.reg_write(UC_M68K_REG_D7,0)
    cpu.emu_start(0x3021a,0x3023c if word & 0xc000 else 0x30252,count=30)
    assert cpu.reg_read(UC_M68K_REG_PC)==(0x3023c if word & 0xc000 else 0x30252)
    assert cpu.reg_read(UC_M68K_REG_A2)==record+0x18
    assert cpu.reg_read(UC_M68K_REG_A1)==0x20a78
    assert cpu.reg_read(UC_M68K_REG_D5)&65535==0x200
    assert cpu.reg_read(UC_M68K_REG_D6)&65535==0x8100
print('PASS: five bounded record prefixes')
