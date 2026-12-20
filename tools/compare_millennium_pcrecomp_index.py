#!/usr/bin/env python3
"""Compare the admitted Millennium index prefix with an offline PCrecomp lift."""

import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from zipfile import ZipFile

ARCHIVE_SHA256 = "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123"
IMAGE_SHA256 = "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
MEMBER = "millennium-return-to-earth-2-2/2200AD.EXE"
ROOT = Path(__file__).resolve().parents[1]


def verified_image(archive):
    with archive.open("rb") as source:
        digest = hashlib.sha256()
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != ARCHIVE_SHA256:
        raise ValueError("unexpected archive identity")
    with ZipFile(archive) as source:
        info = source.getinfo(MEMBER)
        if info.file_size != 54391:
            raise ValueError("unexpected image size")
        image = source.read(info)
    if hashlib.sha256(image).hexdigest() != IMAGE_SHA256:
        raise ValueError("unexpected image identity")
    return image


def external_cache(cache, archive):
    cache = cache.resolve()
    for protected in (ROOT, archive.resolve().parent):
        if cache == protected or protected in cache.parents:
            raise ValueError("cache must be outside repository and media directory")
    if not cache.is_dir():
        raise ValueError("cache directory must already exist")
    return cache


def index_prefix(image):
    if len(image) < 0x5B37 - 0x100:
        raise ValueError("truncated image")
    return image[0x5B1F - 0x100:0x5B37 - 0x100]


def lift_prefix(image, pcrecomp):
    sys.dont_write_bytecode = True
    sys.path[:0] = [str(pcrecomp / "tools/disasm"), str(pcrecomp / "tools/lift")]
    from decode16 import Decoder
    from lift16 import Lifter

    code = index_prefix(image)
    instructions = Decoder(code).decode_all()
    if sum(i.length for i in instructions) != len(code) or any(
        i.mnemonic == "db" for i in instructions
    ):
        raise ValueError("prefix does not decode completely")

    class BoundedLifter(Lifter):
        def _tail_jump(self, target):
            if target != len(code):
                raise ValueError("unexpected outgoing tail")
            return "return;"

    return BoundedLifter().lift_function("index_prefix", instructions, 0)


HARNESS = r"""
int main(void) {
    CPU cpu = {0};
    cpu.mem = calloc(1, MEM_SIZE);
    if (!cpu.mem) return 2;
    cpu.ds = 0x1000;
    cpu.ss = 0x2000;
    cpu.sp = 0xfffe;
    mem_write16(&cpu, cpu.ds, 0x105c, 180);
    index_prefix(&cpu);
    printf("%u %u %u %u %u %u %u %u %u %u\n", cpu.ax, cpu.bx, cpu.cx,
           cpu.dx, cpu.si, cpu.di, cpu.bp, cpu.sp, cpu.flags,
           mem_read16(&cpu, cpu.ss, cpu.sp));
    free(cpu.mem);
    return 0;
}
"""


def compare(image, pcrecomp, cache):
    generated = lift_prefix(image, pcrecomp)
    with tempfile.TemporaryDirectory(dir=cache) as temporary:
        directory = Path(temporary)
        source, executable = directory / "comparison.c", directory / "comparison"
        source.write_text('#include "cpu.h"\n#include <stdio.h>\n#include <stdlib.h>\n'
                          + generated + "\n" + HARNESS)
        env = dict(os.environ, TMPDIR=str(cache), PYTHONDONTWRITEBYTECODE="1")
        subprocess.run([os.environ.get("CC", "cc"), "-std=gnu11", "-I",
                        str(pcrecomp / "runtime/recomp16"), str(source),
                        "-o", str(executable)], check=True, env=env)
        values = list(map(int, subprocess.check_output(
            [str(executable)], text=True, env=env).split()))
    # The checkpoint establishes the pushed scaled index. The other fields
    # are a PCrecomp regression baseline, with zeroed initial registers/flags.
    if len(values) != 10 or values[8] != 68:
        raise ValueError("lift differs from the PCrecomp flag baseline")
    if values[:8] != [0, 0, 0, 0, 0, 0, 0, 0xFFFC] or values[9] != 0:
        raise ValueError("lift differs from the admitted index checkpoint")
    return values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ("archive", "pcrecomp", "cache"):
        parser.add_argument("--" + option, type=Path, required=True)
    args = parser.parse_args()
    cache = external_cache(args.cache, args.archive)
    compare(verified_image(args.archive), args.pcrecomp.resolve(), cache)
    print("PASS: admitted index=0, count=180, pushed CX=0, SP=fffc")


if __name__ == "__main__":
    main()
