import sys, zipfile, hashlib, random
from pathlib import Path
sys.path.insert(0,str(Path.cwd()/"tools"))
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import *

root=Path.home()/".projecteon"
image=read_adf(root/"Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip")[0x5b000:]
with zipfile.ZipFile(root/"Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 2 of 2).zip") as z:
    disk=z.read(z.namelist()[0])
assert hashlib.sha256(disk).hexdigest()=="99909db1e190be02e049084743af44f00e331be6bf2d97b4831ada5fe4c30b4a"
workspace=disk[0xbb000:0xdc000]+disk[0x29400:0x38600]
assert hashlib.sha256(workspace).hexdigest()=="90d6384cb645e2d61a05e4a353e614985e871377ab0efcbba492b045b9824770"
source=workspace[0x3ac0:]

def decode(s, original):
    dest=bytearray(original)
    pos=4
    n=0
    def emit(a,b):
        nonlocal n
        if n>=12*111*4: return False
        plane=n//(12*111)
        row=(n//12)%111
        col=n%12
        at=4+plane*0x1e00+row*0x40+col*2
        dest[at:at+2]=bytes([a,b])
        n+=1
        return True
    while n<12*111*4:
        ctl=s[pos];pos+=1
        fam=ctl>>6
        count=ctl&63
        if fam==0:
            count=ctl or 65536
            for _ in range(count):
                if n==12*111*4:break
                if not emit(s[pos],s[pos+1]):break
                pos+=2
        else:
            if fam==1:
                a=b=s[pos];pos+=1
            else:
                if fam==2:
                    count=(count<<8)|s[pos];pos+=1
                a,b=s[pos+1],s[pos]
            count=count or 65536
            for _ in range(count):
                if not emit(a,b):break
            if fam>=2 and n<12*111*4:pos+=2
    return dest,pos

rng=random.Random(23)
original=rng.randbytes(0x7800)
original=bytearray(original)
for row in range(480):
    original[row*64:row*64+32]=original[row*64+32:row*64+64]
expected,cursor=decode(source,original)
assert cursor==4273
assert hashlib.sha256(source[:4275]).hexdigest()=="0f8f1a046db29a9dbd957dba0d1484424d638be93dabcec5a92c88824eec189a"
cpu=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
cpu.mem_map(0,0x1000000)
cpu.mem_write(0,image)
cpu.mem_write(0x800000,workspace)
cpu.mem_write(0x256c0,bytes(original))
def put(at,value,size):
    cpu.mem_write(at,value.to_bytes(size,"big"))
put(0x12fdc,0x800000,4);put(0x12fec,0xb1000,4)
put(0x19d30,0x1a376,4);put(0x1a378,1,2)
put(0x309bd,0,1);put(0xaffff0,0xb0000,4)
cpu.mem_write(0xb1000-0xc0,b"\x4e\x75")
cpu.reg_write(UC_M68K_REG_SR,0x2700)
cpu.reg_write(UC_M68K_REG_A7,0xaffff0)
seen=[]
def hook(c,pc,size,ud):
    if pc in (0x41b7c,0x41c32,0x41c70,0x41d44,0x41d60,0x41d42,0x30a32):
        if pc==0x41d60:return
        seen.append((hex(pc),hex(c.reg_read(UC_M68K_REG_D0)),hex(c.reg_read(UC_M68K_REG_A4))))
cpu.hook_add(UC_HOOK_CODE,hook)
cpu.emu_start(0x309be,0xb0000,count=3000000)
assert cpu.reg_read(UC_M68K_REG_PC)==0xb0000
actual=bytes(cpu.mem_read(0x256c0,0x7800))
assert actual==expected, next((hex(i) for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),"length")
print("Verified full caller",seen)
print("Source consumed",cursor,"source SHA256",hashlib.sha256(source[:cursor]).hexdigest())
print("Scratch SHA256",hashlib.sha256(actual).hexdigest())
for at,n in ((0x41b7c,0xb6),(0x41c32,0x40),(0x41c70,0x1d2),(0x41724,14),(0x41170,0x4c),(0x309be,0x74)):
    print(hex(at),hex(n),hashlib.sha256(image[at:at+n]).hexdigest())
