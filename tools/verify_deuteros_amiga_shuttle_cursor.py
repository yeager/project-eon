import sys, random, hashlib
from pathlib import Path
sys.path.insert(0,str(Path.cwd()/"tools"))
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *
image=read_adf(Path.home()/".projecteon/Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip")[0x5b000:]
cpu=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0,0x1000000)
cpu.mem_write(0,image)
def put(at,val,n):cpu.mem_write(at,val.to_bytes(n,'big'))
record=0x1a376
display=0x900000
put(0x19d30,record,4);put(record+2,1,2);put(record+3,1,1)
put(0x1f168,display,4);put(0xaffff0,0xb00000,4)
src=random.Random(301).randbytes(0x7d00)
cpu.mem_write(display,src)
cpu.reg_write(UC_M68K_REG_SR,0x2700)
cpu.reg_write(UC_M68K_REG_A7,0xaffff0)
cpu.emu_start(0x30514,0xb00000,count=500000)
assert cpu.reg_read(UC_M68K_REG_PC)==0xb00000
out=bytearray(src)
for row in range(4):
    for col in range(3):
        indexes=[p*0x1f40+(16+row)*40+20+col for p in range(4)]
        for bit in range(8):
            mask=0x80>>bit
            colour=sum(1<<p for p in range(4) if out[indexes[p]]&mask)
            if colour==14:
                for p in range(4):
                    out[indexes[p]]=(out[indexes[p]]&~mask)|(mask if p==0 else 0)
actual=bytes(cpu.mem_read(display,0x7d00))
assert actual==out
assert bytes(cpu.mem_read(0x411b6,8))==bytes.fromhex('0014001000040003')
print('Verified original cursor loop, all 32000 display bytes including untouched regions',hashlib.sha256(out).hexdigest())
