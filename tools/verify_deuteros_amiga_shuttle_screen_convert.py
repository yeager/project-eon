import sys, random
from pathlib import Path
sys.path.insert(0,str(Path.cwd()/"tools"))
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import UC_CPU_M68K_M68000, UC_M68K_REG_PC, UC_M68K_REG_A7, UC_M68K_REG_SR

adf=read_adf(Path.home()/'.projecteon/Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip')
cpu=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0,0x100000)
cpu.mem_write(0,adf[0x5b000:])
rng=random.Random(149)
src=rng.randbytes(0x7800)
dst=rng.randbytes(0x7d00)
cpu.mem_write(0x256c0,src)
cpu.mem_write(0x90000,dst)
cpu.mem_write(0x1f168,(0x90000).to_bytes(4,'big'))
cpu.mem_write(0xafff0,(0xb0000).to_bytes(4,'big'))
cpu.reg_write(UC_M68K_REG_SR,0x2700)
cpu.reg_write(UC_M68K_REG_A7,0xafff0)
cpu.emu_start(0x2df42,0xb0000,count=2000000)
assert cpu.reg_read(UC_M68K_REG_PC)==0xb0000
expected=bytearray(dst)
for plane in range(4):
    for row in range(30):
        source=plane*0x1e00+row*256
        dest=plane*8000+0x1817+row*40
        for col in range(8):
            value=0
            for n in range(4):
                for bit in range(2):
                    value|=((src[source+col*4+n]>>(3 if bit else 7))&1)<<(7-n*2-bit)
            if col==7:value=(value&0xf0)|(expected[dest+col]&0x0f)
            expected[dest+col]=value
assert bytes(cpu.mem_read(0x90000,0x7d00))==expected
print('Verified planar conversion and untouched display bytes')
