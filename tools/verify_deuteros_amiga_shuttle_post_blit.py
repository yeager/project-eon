import sys, hashlib
from pathlib import Path
sys.path.insert(0,str(Path.cwd()/"tools"))
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_PC, UC_M68K_REG_A7, UC_M68K_REG_SR

adf=read_adf(Path.home()/'.projecteon/Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip')
image=adf[0x5b000:]
cpu=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0,0x100000)
cpu.mem_write(0,image)
def put(at,n,size):cpu.mem_write(at,n.to_bytes(size,'big'))
put(0x19d30,0x1a376,4)
put(0x1a378,1,2)
put(0x309bd,0,1)
put(0x309bc,0,1)
scratch=bytes((i*37+i//64)%256 for i in range(0x7800))
cpu.mem_write(0x256c0,scratch)
put(0xafff0,0xb0000,4)
cpu.reg_write(UC_M68K_REG_SR,0x2700)
cpu.reg_write(UC_M68K_REG_A7,0xafff0)
cpu.emu_start(0x30586,0x309fa,count=200000)
assert cpu.reg_read(UC_M68K_REG_PC)==0x309fa
assert bytes(cpu.mem_read(0x309bc,2))==bytes([1,5])
expected=bytearray(scratch)
for row in range(480):expected[row*64:row*64+32]=scratch[row*64+32:row*64+64]
assert bytes(cpu.mem_read(0x256c0,0x7800))==expected
print('Verified post-blit status and scratch shift')
