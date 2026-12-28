"""Verify the bounded initial Atari sidebar modal with original media."""
import argparse
import hashlib,zipfile
from unicorn import Uc,UC_ARCH_M68K,UC_MODE_BIG_ENDIAN,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.m68k_const import *
from verify_deuteros_atari_vbl_prefix import intro_from_archive

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("disk1")
p=parser.parse_args().disk1
intro=intro_from_archive(p)
with zipfile.ZipFile(p) as z: disk=z.read(z.namelist()[0])
menu=bytearray()
for t in range(0x10e00//0x1200,(0x10e00+0x5200+0x11ff)//0x1200):
    o=((t%80)*2+t//80)*0x1200
    menu.extend(disk[o:o+0x1200])
for lang in range(3):
    c=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN)
    c.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    c.mem_map(0,0x100000); c.mem_map(0xff0000,0x10000); c.mem_write(0xb000,bytes(intro))
    if lang: c.mem_write(0x144cc,bytes(menu[(lang-1)*0x2880:lang*0x2880]))
    def put(a,v,n): c.mem_write(a,v.to_bytes(n,'big'))
    def get(a,n): return int.from_bytes(c.mem_read(a,n),'big')
    for a,v,n in ((0x178e4,0x144cc,4),(0x17904,0x173d6,4),(0x17908,1,4),
        (0x16e40,0x71100,4),(0x178f6,0,1),(0x79ffc,0x90000,4)):
        put(a,v,n)
    c.reg_write(UC_M68K_REG_SR,0x2700)
    c.reg_write(UC_M68K_REG_A7,0x79ffc)
    c.reg_write(UC_M68K_REG_D0,0x153)
    stop=[0]; trace=[]; writes=set()
    def write_hook(_m,_kind,address,size,_value,_data):
        if stop[0] in (5,6,13) and 0x71100<=address<0x78e00:
            writes.update(range(address,address+size))
    c.hook_add(UC_HOOK_MEM_WRITE,write_hook)
    def hook(m,a,_size,_data):
        if a==0x2c120:
            # XBIOS Setpalette is a host service in this CPU fixture.
            m.reg_write(UC_M68K_REG_PC,0x2c122)
            return
        if stop[0]==16 and a==0x16e78:
            m.emu_stop()
            return
        if stop[0]==15 and a==0x188f4:
            m.emu_stop()
            return
        if stop[0]==11 and a==0x18a16:
            m.emu_stop()
            return
        if a==0x17b90: m.reg_write(UC_M68K_REG_PC,0x17b9a)
        elif a==0x17b86: m.reg_write(UC_M68K_REG_PC,0x17b8c)
        elif a==0x29fe2 and stop[0] in (0,16):
            sp=m.reg_read(UC_M68K_REG_A7)
            target=int.from_bytes(m.mem_read(sp,4),'big')
            m.reg_write(UC_M68K_REG_A7,sp+4); m.reg_write(UC_M68K_REG_PC,target)
        elif stop[0] and a in (0x1c0d0,0x18e10,0x18adc,0x1be1a,0x1c0ee,0x1c0f6,0x1c10c,0x1c110,0x1c12a,0x1c150,0x1c188,0x1c192,0x18342,0x18bfc,0x16e78,0x1a4f8):
            trace.append(hex(a))
            if a in (0x1c10c,0x1c188): m.mem_write(0x17fce,bytes(2))
            if ((stop[0]==1 and a==0x1c110) or (stop[0]==2 and a==0x1c12a)
                or (stop[0]==3 and a==0x18342) or (stop[0]==4 and a==0x1a4f8)
                or (stop[0]==5 and a==0x16e78)): m.emu_stop()
    c.hook_add(UC_HOOK_CODE,hook)
    c.emu_start(0x17b30,0x90000,count=3000000)
    assert c.reg_read(UC_M68K_REG_PC)==0x90000
    def call():
        c.reg_write(UC_M68K_REG_A7,0x79ffc); put(0x79ffc,0x90000,4)
        c.emu_start(0x1a424,0x90000,count=1000000)
    for a,v,n in ((0x17fc2,0,2),(0x17fc8,16,2),(0x17fce,0,2),
        (0x1a3f6,0,4),(0x1a416,0,4),(0x1a422,0,1),(0x2a49a,3,2),
        (0xb01a,0xb008,4),(0x13e86,1,1),(0x13e88,0,4),(0x13e8c,0,4),
        (0x17fd3,0,2),(0x17fd6,0x18502,4),(0x2c056,0x71100,4),
        (0x18888,7,2),(0x18848,0,2),(0x18842,0,2),(0x1884a,0xf690,2),
        (0x1884c,1,4),(0x1885d,0,1),(0x29f12,0x2a866,4),(0x29f94,0,1),
        (0x298a6,0,1),(0x298a8,0xf0,2)):
        put(a,v,n)
    call(); assert c.reg_read(UC_M68K_REG_PC)==0x90000 and get(0x1a3f6,4)==26
    put(0x17fce,1,2); stop[0]=1
    call(); assert c.reg_read(UC_M68K_REG_PC)==0x1c110
    assert trace[-1]=='0x1c110' and '0x18e10' in trace and '0x18adc' in trace
    assert get(0x11d54,4)==6000 and get(0x11d58,2)==0
    assert get(0x18888,2)==1 and get(0x1a402,2)==1 and get(0x17fd4,1)==1
    assert get(0x1c0ce,2)==7 and get(0x18888,2)==1
    assert get(0x18842,2)==0 and get(0x18848,2)==0x38
    assert get(0x1884a,2)==0x3c and get(0x1884c,4)==0x64
    assert get(0x2807c,2)==0 and get(0x298a8,2)==0xf0
    for dest,src in ((0x29b52,0x2b1f6),(0x29bf2,0x2b180)):
        assert c.mem_read(dest,34)==c.mem_read(src+2,34)
    tile=bytes(c.mem_read(0x71100+64*160+r*160+(col//2)*8+(col&1)+plane*2,1)[0]
        for r in range(16) for col in range(3) for plane in range(4))
    assert hashlib.sha256(tile).hexdigest()=="80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967"
    # The first modal wait is long enough to trigger the installed VBL
    # timer. Verify its first world step without changing the input fixture.
    saved_cpu=c.context_save()
    saved_ram=bytes(c.mem_read(0,0x100000))
    stop[0]=11
    old_clock=get(0x170f6,4)
    old_score=get(0xb78e,4)
    def vbl_timer():
        stop[0]=15
        clock=get(0x18850,4)
        c.emu_start(0x18898,0x90000,count=1000)
        assert c.reg_read(UC_M68K_REG_PC)==0x188f4
        assert get(0x18850,4)==(clock+4)&0xffffffff
        stop[0]=11
        c.emu_start(0x18962,0x90000,count=100000)
        assert c.reg_read(UC_M68K_REG_PC)==0x18a16
    vbl_timer()
    assert get(0x170f6,4)==(old_clock+4)&0xffffffff
    assert get(0x1885d,1)==1 and get(0x18848,2)==0
    assert get(0xb78e,4)==(old_score+100)&0xffffffff
    put(0xb7f6,1,1)
    stop[0]=13
    c.reg_write(UC_M68K_REG_A7,0x79ffc); put(0x79ffc,0x90000,4)
    c.emu_start(0x1be1a,0x90000,count=1000000)
    assert c.reg_read(UC_M68K_REG_PC)==0x90000
    assert (get(0x11d81,1),get(0x11d83,1),get(0x13f30,1))==(128,128,1)
    assert get(0x1885d,1)==0 and get(0x1b450,1)==1 and get(0x2807a,2)==8
    assert len(writes)==320
    assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==(
        "8cce12929952d33a4fc8b50be017f02f1c23b3c5d144632a57befb5f81583a40")
    for i in range(15):
        vbl_timer()
        assert get(0x1885d,1)==(1 if i==14 else 0)
    seed=get(0x17064,2)
    clock=get(0x18850,4)
    counters=[]
    # The coefficient is the low byte of each source word.
    for i in range(8):
        index=seed&0xfffe
        if index>=0x8000: index-=0x10000
        random=(get(0x196b4+index,2)+clock)&0xffffffff
        seed=(seed+random)&0xffff
        counters.append((((random&0x7fff)*get(0x14399+2*i,1))|0x8032)&0xffff)
    writes.clear()
    stop[0]=13
    c.reg_write(UC_M68K_REG_A7,0x79ffc); put(0x79ffc,0x90000,4)
    c.emu_start(0x1be1a,0x90000,count=1000000)
    assert c.reg_read(UC_M68K_REG_PC)==0x90000
    assert (get(0x11d81,1),get(0x11d83,1),get(0x13f30,1))==(0,0,2)
    assert get(0x1885d,1)==0
    assert get(0x17064,2)==seed
    assert [get(0x11d70+2*i,2) for i in range(8)]==counters
    assert get(0x17064,2)==0x7bc and get(0x18850,4)==0x40
    assert hashlib.sha256(c.mem_read(0x11d70,16)).hexdigest()==(
        "a14a4c86ebca742429bdc9c1f0bda37cf6dfbc3f3f6f6c81862e1ef51819d006")
    assert len(writes)==320
    assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==(
        "2523c68161e38e8d735d4ebccf63c8c932bb303cf31f0481b7e58f6bab3ad4a6")
    for i in range(15):
        vbl_timer()
        assert get(0x1885d,1)==(1 if i==14 else 0)
    counters_before=bytes(c.mem_read(0x11d70,16))
    seed_before=get(0x17064,2)
    writes.clear()
    stop[0]=13
    c.reg_write(UC_M68K_REG_A7,0x79ffc); put(0x79ffc,0x90000,4)
    c.emu_start(0x1be1a,0x90000,count=1000000)
    assert c.reg_read(UC_M68K_REG_PC)==0x90000
    assert (get(0x11d81,1),get(0x11d83,1),get(0x13f30,1))==(128,128,3)
    assert get(0x1885d,1)==0 and get(0x17064,2)==seed_before
    assert bytes(c.mem_read(0x11d70,16))==counters_before
    assert len(writes)==320
    assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==(
        "0ecac07972d98ebec40c2000a2510088e9b179fe4bf99fdc3a125e149daa8a7a")
    for i in range(15):
        vbl_timer()
        assert get(0x1885d,1)==(1 if i==14 else 0)
    counters_before=[get(0x11d70+2*i,2) for i in range(8)]
    coefficients=[get(0x14398+2*i,1) for i in range(8)]
    writes.clear()
    stop[0]=13
    c.reg_write(UC_M68K_REG_A7,0x79ffc); put(0x79ffc,0x90000,4)
    c.emu_start(0x1be1a,0x90000,count=1000000)
    assert c.reg_read(UC_M68K_REG_PC)==0x90000
    assert (get(0x11d81,1),get(0x11d83,1),get(0x13f30,1))==(0,0,4)
    assert get(0x1885d,1)==0 and get(0x17064,2)==seed_before
    assert [get(0x11d70+2*i,2) for i in range(8)]==[
        ((counter&0x7fff)-coefficient)|0x8000
        for counter,coefficient in zip(counters_before,coefficients)]
    assert [get(0x11d86+2*i,2) for i in range(8)]==coefficients
    assert len(writes)==320 and get(0x18850,4)==0xb8
    assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==(
        "43c49c560700fa86d72231d14014b0895b7a4c04da888c7b38915cc1887188c5")
    for step,screen_hash in ((5,"0043acc4a997844c3f9279936f1d369fc2b81ce5bbea580fe9aa11aaba0de871"),
                             (6,"7d919d300fb017d20cbe8581735c30f41391b1f7c1460262630e5a25ced61c0e")):
        for i in range(15):
            vbl_timer()
            assert get(0x1885d,1)==(1 if i==14 else 0)
        counters_before=[get(0x11d70+2*i,2) for i in range(8)]
        sums_before=[get(0x11d86+2*i,2) for i in range(8)]
        writes.clear(); stop[0]=13
        c.reg_write(UC_M68K_REG_A7,0x79ffc); put(0x79ffc,0x90000,4)
        c.emu_start(0x1be1a,0x90000,count=1000000)
        assert c.reg_read(UC_M68K_REG_PC)==0x90000 and get(0x13f30,1)==step
        assert (get(0x11d81,1),get(0x11d83,1))==((128,128) if step==5 else (0,0))
        assert get(0x1885d,1)==0 and get(0x17064,2)==seed_before
        assert [get(0x11d70+2*i,2) for i in range(8)]==[
            (((old-coeff)&0x7fff)|0x8000) if step==6 else old
            for old,coeff in zip(counters_before,coefficients)]
        assert [get(0x11d86+2*i,2) for i in range(8)]==[
            old+(coeff if step==6 else 0) for old,coeff in zip(sums_before,coefficients)]
        assert len(writes)==320
        assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==screen_hash
    # The seconds flag can remain set while the foreground redraw flag
    # is clear. $1ad26 tests only the latter on returning to idle.
    assert get(0x1885c,1)==1 and get(0x1885d,1)==0
    for step in range(7,101):
        for i in range(15):
            vbl_timer()
            assert get(0x1885d,1)==(1 if i==14 else 0)
        assert get(0x1885e,1)==(1 if step==100 else 0)
        counters_before=[get(0x11d70+2*i,2) for i in range(8)]
        sums_before=[get(0x11d86+2*i,2) for i in range(8)]
        writes.clear(); stop[0]=13
        c.reg_write(UC_M68K_REG_A7,0x79ffc); put(0x79ffc,0x90000,4)
        c.emu_start(0x1be1a,0x90000,count=1000000)
        assert c.reg_read(UC_M68K_REG_PC)==0x90000 and get(0x13f30,1)==step
        assert get(0x1885d,1)==0 and get(0x1885e,1)==0 and get(0x17064,2)==seed_before
        carry=step%2==0
        assert [get(0x11d70+2*i,2) for i in range(8)]==[
            ((old-coeff)&0x7fff)|0x8000 if carry else old
            for old,coeff in zip(counters_before,coefficients)]
        assert [get(0x11d86+2*i,2) for i in range(8)]==[
            old+(coeff if carry else 0) for old,coeff in zip(sums_before,coefficients)]
    assert len(writes)==320
    assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==(
        "259fa28556cb0d1cc6aefd84b96a0ff3a85c195916b10d799b7e3f07543a0275")
    assert hashlib.sha256(c.mem_read(0x117c2,170*8)).hexdigest()==(
        "e5fa86d863f367b89108b44b23ea6b051f772ee32636442cc4dc9f5de35c44d7")
    for step in range(101,301):
        for i in range(15):
            vbl_timer()
            assert get(0x1885d,1)==(1 if i==14 else 0)
        assert get(0x1885e,1)==(1 if step%100==0 else 0)
        seed=[get(0x17064,2)]; clock=get(0x18850,4)
        expected=[]; sums=[]
        def random_value():
            index=seed[0]&0xfffe
            if index>=0x8000: index-=0x10000
            value=(get(0x196b4+index,2)+clock)&0xffffffff
            seed[0]=(seed[0]+value)&0xffff
            return value
        for i in range(8):
            counter=get(0x11d70+2*i,2)
            coeff=get(0x14398+2*i,1); multiplier=get(0x14399+2*i,1)
            total=get(0x11d86+2*i,2)
            if step%2==0:
                if counter&0x8000:
                    remaining=counter&0x7fff
                    if remaining>=coeff:
                        counter=(remaining-coeff)|0x8000
                        total=min(50000,total+coeff)
                    else:
                        counter=(random_value()&7)*multiplier
                elif counter>1:
                    counter-=1
                else:
                    counter=(((random_value()&0x7fff)*multiplier)|0x8032)&0xffff
            expected.append(counter); sums.append(total)
        writes.clear(); stop[0]=13
        c.reg_write(UC_M68K_REG_A7,0x79ffc); put(0x79ffc,0x90000,4)
        c.emu_start(0x1be1a,0x90000,count=1000000)
        assert c.reg_read(UC_M68K_REG_PC)==0x90000 and get(0x13f30,1)==(step-1)%255+1
        assert get(0x17064,2)==seed[0] and get(0x1885d,1)==0 and get(0x1885e,1)==0
        assert [get(0x11d70+2*i,2) for i in range(8)]==expected
        assert [get(0x11d86+2*i,2) for i in range(8)]==sums
        if step==118:
            assert seed[0]==0x7280 and len(writes)==320
            assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==(
                "55647dc410807e1258bcfc00134c439ca71467b8704858b797cdc64481299a41")
    assert hashlib.sha256(c.mem_read(0x117c2,170*8)).hexdigest()==(
        "e5fa86d863f367b89108b44b23ea6b051f772ee32636442cc4dc9f5de35c44d7")
    assert hashlib.sha256(c.mem_read(0xb810,98*0xf6)).hexdigest()==(
        "e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
    assert hashlib.sha256(c.mem_read(0x12376,98*0x18)).hexdigest()==(
        "f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e")
    c.mem_write(0,saved_ram)
    c.context_restore(saved_cpu)
    writes.clear()
    stop[0]=2; trace.clear(); put(0x17fce,1,2)
    c.emu_start(0x1c110,0x90000,count=100000)
    assert c.reg_read(UC_M68K_REG_PC)==0x1c12a
    assert trace==["0x1c110","0x1be1a","0x1c12a"]
    stop[0]=3; trace.clear(); put(0x17fc2,400,2); put(0x17fc8,96,2)
    c.emu_start(0x1c12a,0x90000,count=100000)
    assert c.reg_read(UC_M68K_REG_PC)==0x18342
    assert get(0x18888,2)==7 and get(0x17fc2,2)==74 and get(0x17fc8,2)==96
    assert get(0x18890,2)==0 and get(0x1884a,2)==0xf690 and get(0x1884c,4)==1
    assert get(0x18848,2)==0 and get(0x17fd3,2)==0x100
    tile=bytes(c.mem_read(0x71100+(16+r)*160+(col//2)*8+(col&1)+plane*2,1)[0]
        for r in range(16) for col in range(3) for plane in range(4))
    assert hashlib.sha256(tile).hexdigest()=="a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f"
    stop[0]=4; trace.clear()
    c.emu_start(0x18342,0x90000,count=100000)
    assert c.reg_read(UC_M68K_REG_PC)==0x1a4f8, hex(c.reg_read(UC_M68K_REG_PC))
    assert (get(0x17fc2,2),get(0x17fc8,2),get(0x17fce,2))==(74,96,1)
    assert (get(0x17fe4,1),get(0x17fe6,2),get(0x17fd0,2))==(255,2,50)
    stop[0]=5; trace.clear()
    c.emu_start(0x1a4f8,0x90000,count=1000000)
    assert c.reg_read(UC_M68K_REG_PC)==0x16e78
    assert (get(0x13e88,4),get(0x13e8c,4))==(0x80000000,0xf1)
    hashes=("f48abf6268a03de0dca95102d2898ad50e6242f860b371692dbb27d0ac8d0451",
        "ddda8b9afd127ea04e9cfa1ff7355b78401a88af4f314af958d0b91353f69b36",
        "60c5fd5e8aa8c8add507eba23fc2db776d96c3e53913853b8379a7a0248a566c")
    assert len(writes)==576
    assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==hashes[lang]
    writes.clear(); stop[0]=6; put(0x17fce,0,2)
    c.emu_start(0x16e78,0x90000,count=100000)
    assert c.reg_read(UC_M68K_REG_PC)==0x90000
    assert (get(0x1a3f6,4),get(0x1a402,2),get(0x1a404,2))==(0,0,1)
    assert len(writes)==960
    assert hashlib.sha256(bytes(c.mem_read(a,1)[0] for a in sorted(writes))).hexdigest()==(
        "3dc463a76fc170607c07b104c3cb531362ce7d6e10c1a34e0c0f370aeae08ce8")
    # A second Advance Time entry retains the simulation phase. The
    # foreground dispatches through the same action after status release.
    stop[0]=0
    put(0x17fc2,0,2); put(0x17fc8,16,2)
    call()
    assert get(0x1a402,2)==1 and get(0x1a3f6,4)==26
    put(0x17fce,1,2); stop[0]=1
    call()
    assert c.reg_read(UC_M68K_REG_PC)==0x1c110
    assert get(0x18888,2)==1 and get(0x1884a,2)==60
    modal_sp=c.reg_read(UC_M68K_REG_A7)
    stop[0]=0
    c.reg_write(UC_M68K_REG_A7,0x8fffc)
    for _ in range(15):
        vbl_timer()
    stop[0]=0
    c.reg_write(UC_M68K_REG_A7,0x8fffc); put(0x8fffc,0x90000,4)
    c.emu_start(0x1be1a,0x90000,count=1000000)
    assert c.reg_read(UC_M68K_REG_PC)==0x90000
    assert get(0x13f30,1)==1 and get(0x1885d,1)==0
    stop[0]=2; put(0x17fce,1,2)
    c.reg_write(UC_M68K_REG_A7,modal_sp)
    c.emu_start(0x1c110,0x90000,count=100000)
    assert c.reg_read(UC_M68K_REG_PC)==0x1c12a
    stop[0]=3; put(0x17fc2,400,2); put(0x17fc8,96,2)
    c.emu_start(0x1c12a,0x90000,count=100000)
    stop[0]=4; c.emu_start(0x18342,0x90000,count=100000)
    assert c.reg_read(UC_M68K_REG_PC)==0x1a4f8, hex(c.reg_read(UC_M68K_REG_PC))
    assert get(0x13e88,4)==0x80000000 and get(0x13e8c,4)==0xf1
    stop[0]=5; c.emu_start(0x1a4f8,0x90000,count=1000000)
    assert c.reg_read(UC_M68K_REG_PC)==0x16e78
    assert get(0x13e88,4)==0x80000000 and get(0x13e8c,4)==0xf1
    stop[0]=0; put(0x17fce,0,2)
    c.emu_start(0x16e78,0x90000,count=100000)
    assert c.reg_read(UC_M68K_REG_PC)==0x90000
    put(0x11d1e,0x11dc6,4)
    for visit in range(2):
        put(0x17fc2,20,2); put(0x17fc8,96,2)
        stop[0]=0; call()
        assert get(0x1a402,2)==9 and get(0x1a3f6,4)==13
        put(0x17fce,1,2); stop[0]=16; call()
        assert c.reg_read(UC_M68K_REG_PC)==0x16e78
        assert get(0x11dc6,2)==0 and get(0x1d208,2)==13
        assert get(0x1aea6,2)==4 and get(0x13e86,1)==1
        stop[0]=0; put(0x17fce,0,2)
        c.emu_start(0x16e78,0x90000,count=100000)
        assert c.reg_read(UC_M68K_REG_PC)==0x90000
    print("Verified sidebar modal for language",lang+1)
