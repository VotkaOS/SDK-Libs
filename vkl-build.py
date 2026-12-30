#!/usr/bin/env python3
"""Builds a VotkaOS plugin. Does the same as vkl-build.sh, but also works on Windows without WSL.

usage: python vkl-build.py plugin.c [more.c ...] [-o out.vkl] [--pack]
       --pack  compress the plugin; it unpacks itself when it starts (API 2 and 3, for big ones)
needs: gcc, ld and objcopy.  Windows: MinGW-w64, for example  winget install BrechtSanders.WinLibs.POSIX.UCRT
"""
import os
import re
import struct
import subprocess
import sys
import tempfile
import zlib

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


def build(srcs, out, tmp, windows, extra=(), base=None):
    """compiles and links; returns the memory the plugin needs"""
    script = open(os.path.join(DIR, "vkl.ld"), encoding="utf-8").read()
    if base:
        script = re.sub(r"(?m)^    \. = .*;$", "    . = 0x%x;" % base, script, count=1)
    ld = os.path.join(tmp, "vkl.ld")
    open(ld, "w", encoding="utf-8").write(script)
    # with MinGW, -fdata-sections writes empty arrays into the file
    flags = FLAGS + (["-fno-leading-underscore", "-mno-stack-arg-probe"] if windows else ["-fcf-protection=none", "-fdata-sections"])
    objs = []
    for i, src in enumerate(srcs):
        objs.append(os.path.join(tmp, "p%d.o" % i))
        run("gcc", *flags, *extra, "-I" + os.path.join(DIR, "include"), "-I" + (os.path.dirname(src) or "."), "-c", src, "-o", objs[-1])
    image = os.path.join(tmp, "p.bin")
    mode = ["-m", "i386pe", "--image-base", "0", "--section-alignment", "16", "--file-alignment", "16"] if windows else ["-m", "elf_i386"]
    run("ld", *mode, "-T", ld, "--gc-sections", *objs, "-o", image)
    run("objcopy", "-O", "binary", *sum((["-j", s] for s in (".vkhdr", ".text", ".rodata", ".data", ".vkend")), []), image, out)
    syms = {n: int(v, 16) for v, _, n in (l.split() for l in run("nm", image).splitlines() if len(l.split()) == 3)}
    return syms["vkl_mem_end"] - syms["vkl_base"]


def main():
    args, srcs, out, pack = sys.argv[1:], [], None, False
    while args:
        a = args.pop(0)
        if a == "-o" and args:
            out = args.pop(0)
        elif a == "--pack":
            pack = True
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
    with tempfile.TemporaryDirectory() as tmp:
        if not pack:
            mem = build(srcs, out, tmp, windows)
        else:
            full = os.path.join(tmp, "full.bin")
            mem = 0x20000 + build(srcs, full, tmp, windows, base=0x720000)
            data = open(full, "rb").read()
            _, api, name, version, min_os, entry, desc = struct.unpack_from("<II16sIII48s", data)
            if entry < 0x720000:
                sys.exit("the linker did not use the address of the packed program")
            if api < 2:
                sys.exit("--pack needs API 2 or 3")
            z = zlib.compressobj(9, zlib.DEFLATED, -15)
            small = z.compress(data) + z.flush()
            binary = os.path.join(tmp, "packed.bin").replace("\\", "/")
            open(binary, "wb").write(small)
            text = lambda b: '"%s"' % b.split(b"\0")[0].decode("ascii").replace("\\", "\\\\").replace('"', '\\"')
            with open(os.path.join(tmp, "packed.h"), "w") as f:
                f.write("#define VKL_API %d\n#define PACK_NAME %s\n#define PACK_DESC %s\n#define PACK_VERSION %du\n#define PACK_OS %du\n#define PACK_ENTRY %du\n#define PACK_SIZE %d\n#define PACK_FULL %d\n"
                        "#define PACK_FILE \"%s\"\n#define PACK_SECTION \"%s\"\n" % (api, text(name), text(desc), version, min_os, entry, len(small), len(data), binary, ".section .rdata" if windows else ".section .rodata"))
            build([os.path.join(DIR, "tools", "vkl-stub.c")], out, tmp, windows, extra=["-I" + tmp])
            print("packed: %d -> %d bytes" % (len(data), os.path.getsize(out)))
    return subprocess.run([sys.executable, os.path.join(DIR, "tools", "vkl-check.py"), out, "--mem", str(mem)]).returncode


if __name__ == "__main__":
    sys.exit(main())
