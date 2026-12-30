#!/usr/bin/env python3
"""Builds a VotkaOS plugin. Does the same as vkl-build.sh, but also works on Windows without WSL.

usage: python vkl-build.py plugin.c [more.c ...] [-o out.vkl]
needs: gcc, ld and objcopy.  Windows: MinGW-w64, for example  winget install BrechtSanders.WinLibs.POSIX.UCRT
"""
import os
import subprocess
import sys
import tempfile

DIR = os.path.dirname(os.path.abspath(__file__))
FLAGS = ("-m32 -march=i386 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables "
         "-fno-ident -mno-sse -mno-mmx -nostdlib -Os -Wall -ffunction-sections").split()


def run(*cmd):
    try:
        p = subprocess.run(cmd, capture_output=True, text=True)
    except FileNotFoundError:
        sys.exit("%s was not found. %s" % (cmd[0], __doc__.split("needs: ")[1].strip()))
    if p.stderr.strip():
        print(p.stderr.strip(), file=sys.stderr)
    if p.returncode:
        sys.exit("%s failed" % cmd[0])
    return p.stdout


def main():
    args, srcs, out = sys.argv[1:], [], None
    while args:
        a = args.pop(0)
        if a == "-o" and args:
            out = args.pop(0)
        elif a.endswith(".vkl"):
            out = a
        elif a.endswith(".c"):
            srcs.append(a)
        else:
            sys.exit("unknown argument: %s" % a)
    if not srcs:
        sys.exit(__doc__)
    out = out or srcs[0][:-2] + ".vkl"
    windows = "mingw" in run("gcc", "-dumpmachine")
    flags = FLAGS + (["-fno-leading-underscore", "-mno-stack-arg-probe"] if windows else ["-fcf-protection=none", "-fdata-sections"])        # with MinGW, -fdata-sections writes empty arrays into the file
    with tempfile.TemporaryDirectory() as tmp:
        objs = []
        for i, src in enumerate(srcs):
            objs.append(os.path.join(tmp, "p%d.o" % i))
            run("gcc", *flags, "-I" + os.path.join(DIR, "include"), "-I" + (os.path.dirname(src) or "."), "-c", src, "-o", objs[-1])
        image = os.path.join(tmp, "p.bin")
        mode = ["-m", "i386pe", "--image-base", "0", "--section-alignment", "16", "--file-alignment", "16"] if windows else ["-m", "elf_i386"]
        run("ld", *mode, "-T", os.path.join(DIR, "vkl.ld"), "--gc-sections", *objs, "-o", image)
        run("objcopy", "-O", "binary", *sum((["-j", s] for s in (".vkhdr", ".text", ".rodata", ".data", ".vkend")), []), image, out)
        syms = {n: int(v, 16) for v, _, n in (l.split() for l in run("nm", image).splitlines() if len(l.split()) == 3)}
    mem = syms["vkl_mem_end"] - syms["vkl_base"]
    return subprocess.run([sys.executable, os.path.join(DIR, "tools", "vkl-check.py"), out, "--mem", str(mem)]).returncode


if __name__ == "__main__":
    sys.exit(main())
