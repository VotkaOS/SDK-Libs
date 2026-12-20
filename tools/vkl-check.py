#!/usr/bin/env python3
"""Check a VotkaOS plugin (.vkl) and print its header.

usage: vkl-check.py FILE.vkl [--elf FILE.elf] [--json]
Exit code 0 = valid, 1 = invalid.  Used by vkl-build.sh and by libs/tools/check_index.py.
"""
import struct, sys, json, re

MAGIC, API, BASE, MEM, MAXSIZE = 0x314C4B56, 1, 0x200000, 0x10000, 4096
HDR = struct.Struct("<II16sIII48s12s")          # 96 bytes

def ver(v): return f"{v >> 16}.{(v >> 8) & 255}.{v & 255}"

def read_header(data):
    if len(data) < HDR.size: raise ValueError("file is smaller than the 96-byte header")
    magic, api, name, version, min_os, entry, desc, _ = HDR.unpack_from(data)
    if magic != MAGIC: raise ValueError("bad magic (not a .vkl file)")
    if api != API: raise ValueError(f"API {api} is not supported (this SDK builds API {API})")
    name = name.split(b"\0")[0].decode("ascii", "replace")
    desc = desc.split(b"\0")[0].decode("utf-8", "replace")
    if not re.fullmatch(r"[a-z0-9_-]{1,15}", name): raise ValueError(f"bad plugin name {name!r}")
    if len(data) > MAXSIZE: raise ValueError(f"{len(data)} bytes: a plugin can be at most {MAXSIZE} bytes")
    if not (BASE + HDR.size <= entry < BASE + len(data)): raise ValueError("entry point is outside the file")
    return dict(name=name, version=ver(version), min_os=ver(min_os), size=len(data), desc=desc, api=api)

def elf_footprint(path):
    d = open(path, "rb").read()
    phoff, phentsize, phnum = struct.unpack_from("<I", d, 28)[0], struct.unpack_from("<H", d, 42)[0], struct.unpack_from("<H", d, 44)[0]
    end = 0
    for i in range(phnum):
        t, off, va, pa, fsz, msz = struct.unpack_from("<IIIIII", d, phoff + i * phentsize)
        if t == 1: end = max(end, va + msz)
    return end - BASE

def main():
    a = sys.argv[1:]
    if not a: print(__doc__); return 1
    path, elf, as_json = a[0], None, "--json" in a
    if "--elf" in a: elf = a[a.index("--elf") + 1]
    try:
        h = read_header(open(path, "rb").read())
        if elf:
            fp = elf_footprint(elf)
            if fp > MEM: raise ValueError(f"needs {fp} bytes of memory, the limit is {MEM}")
            h["memory"] = fp
    except (ValueError, OSError) as e:
        print(f"{path}: INVALID - {e}", file=sys.stderr); return 1
    if as_json: print(json.dumps(h))
    else:
        print(f"{path}: OK  {h['name']} {h['version']}  needs VotkaOS >= {h['min_os']}  {h['size']} bytes  \"{h['desc']}\"")
        if "memory" in h: print(f"  budget: file {h['size']}/{MAXSIZE} bytes, RAM {h['memory']}/{MEM} bytes")
    return 0

if __name__ == "__main__": sys.exit(main())
