#!/bin/sh
# usage: ./vkl-build.sh myplugin.c [output.vkl]
# needs: gcc (with 32-bit support: gcc-multilib on Debian/Ubuntu), ld, objcopy, python3
set -e
SRC="$1"
[ -n "$SRC" ] || { echo "usage: $0 plugin.c [out.vkl]"; exit 1; }
DIR=$(cd "$(dirname "$0")" && pwd)
OUT="${2:-${SRC%.c}.vkl}"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
gcc -m32 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables \
    -fcf-protection=none -mno-sse -mno-mmx -nostdlib -Os -Wall -I"$DIR/include" -c "$SRC" -o "$TMP/p.o"
ld -m elf_i386 -T "$DIR/vkl.ld" --no-warn-rwx-segments "$TMP/p.o" -o "$TMP/p.elf" 2>/dev/null || \
ld -m elf_i386 -T "$DIR/vkl.ld" "$TMP/p.o" -o "$TMP/p.elf"
objcopy -O binary -j .vkhdr -j .text -j .rodata -j .data "$TMP/p.elf" "$OUT"
python3 "$DIR/tools/vkl-check.py" "$OUT" --elf "$TMP/p.elf"
