import argparse
import hashlib
from verify_deuteros_amiga_shuttle_panel import read_adf
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import *

parser = argparse.ArgumentParser(description="Verify bounded shuttle display dispatch")
parser.add_argument("disk1")
stage = read_adf(parser.parse_args().disk1)[0x6e000:0x6e000 + 0x6ca00]
assert hashlib.sha256(stage).hexdigest() == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
for address, size, digest in (
    (0x30274, 6, "c90036995246304f35f298ebf7eca76064ec8fd129dd55ac91ab30680f744e52"),
    (0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af"),
    (0x20abc, 0x1c, "7538434350608604701449a47250d738c864db770c17ce5fdbf49e3b1b5fc7c0"),
    (0x20b20, 0x1c, "ed9908e32c220dad14925e5ffd9db8d26698dbd8cd741c80abc55b814764e632"),
    (0x20b60, 0x10, "c021e72f17a634da0a19e07aa95990b3baae22dbe5155ab2a32fcc6359651dd0"),
    (0x20ad2, 0x1a, "ce2e4a7ffe4e7f110b00155866713d8ce57495cc15d27e2c0a1258131ffceb9d"),
):
    assert hashlib.sha256(stage[address-0x13000:address-0x13000+size]).hexdigest() == digest
for source in (0, 1, 15, 255):
    for changed in (False, True):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x100000)
        cpu.mem_write(0x13000, stage)
        cpu.mem_write(0x1be86, bytes((2,)))
        cpu.mem_write(0x19d48, bytes((source,)))
        value = 0x80000000 | source
        cpu.mem_write(0x1be88, (value ^ int(changed)).to_bytes(4, "big"))
        cpu.mem_write(0x1be8c, (0x13).to_bytes(4, "big"))
        cpu.reg_write(UC_M68K_REG_A7, 0xafffc)
        target = 0x20ae2 if changed else 0x3027a
        cpu.emu_start(0x30274, target, count=100)
        assert cpu.reg_read(UC_M68K_REG_PC) == target
        assert bytes(cpu.mem_read(0x1be88, 8)) == value.to_bytes(4, "big") + (0x13).to_bytes(4, "big")
        if changed:
            assert cpu.reg_read(UC_M68K_REG_D0) == value
            assert cpu.reg_read(UC_M68K_REG_D1) == 0x13
print("PASS: eight bounded shuttle display dispatches")
