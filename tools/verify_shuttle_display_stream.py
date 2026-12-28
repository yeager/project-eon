import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify bounded shuttle display stream")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x20ae2, 0x1e, "d8b9a2decabbc77a49b6f956dbe87569bac1fe3575252b9993a66592f980e000"),
    (0x20af4, 0x26, "65fc1912b0883950ca0b1bf5da63922dfebd26f9d72177d2486a6dbcd1b9f3df"),
    (0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb"),
    (0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e"),
):
    assert hashlib.sha256(stage[address-0x13000:address-0x13000+size]).hexdigest() == digest
for language, stream, language_word in ((0, 0x1d0b5, 0xc33), (1, 0x1d1a4, 0xd22), (2, 0x1d18e, 0xd0c)):
    for source in (0, 13, 255):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0x13000, stage)
        def put(at, value, size):
            cpu.mem_write(at, value.to_bytes(size, "big"))
        def get(at, size):
            return int.from_bytes(cpu.mem_read(at, size), "big")
        # Select the copied language stream, as the Eon title initializer does.
        if language:
            data = stage[0x1d0b5-0x13000:0x1d0b5-0x13000+14]
            cpu.mem_write(stream, data)
        put(0x1c5da, language_word, 2)
        put(0x1f97c, 0x1c482, 4)
        put(0x1f98e, 0, 1)
        put(0x1f99c, 0x1f46e, 4)
        put(0x1f9a0, 1, 4)
        put(0x1f96c, 0x1f964, 4)
        put(0x1f168, 0x50000, 4)
        for i in range(8):
            put(0x1f8ec+i, i+1, 1)
        cpu.reg_write(UC_M68K_REG_D0, 0x80000000 | source)
        cpu.reg_write(UC_M68K_REG_D1, 0x13)
        cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
        # $20ae2 starts after the caller has pushed D1 then D0.
        put(0xafffc, 0x80000000 | source, 4)
        put(0xb0000, 0x13, 4)
        cpu.emu_start(0x20ae2, 0x1ff08, count=10000)
        assert cpu.reg_read(UC_M68K_REG_PC) == 0x1ff08
        row, column = bytes(cpu.mem_read(stream+2, 1))[0], bytes(cpu.mem_read(stream+1, 1))[0]
        cursor = 0x50000 + row*0xa0 + column
        assert get(0x1f974, 4) == cursor
        assert get(0x1f96c, 4) == 0x1f964
        for x in range(18):
            for y in range(8):
                for plane in range(4):
                    assert get(cursor+x+y*0x28+plane*0x1f40, 1) == 2*plane+2
print("PASS: nine bounded shuttle display streams")
