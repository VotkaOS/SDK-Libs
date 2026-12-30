#!/bin/sh
# usage: ./vkl-build.sh plugin.c [more.c ...] [-o out.vkl] [--pack]      (old style "./vkl-build.sh plugin.c out.vkl" works too)
# Windows without WSL: use  python vkl-build.py  instead.
# needs: gcc (with 32-bit support: gcc-multilib on Debian/Ubuntu), ld, objcopy, python3
# Several .c files are linked into ONE plugin (the first file gives the default name). Code that is never
# used is removed (--gc-sections), so big helper headers cost nothing until you call them.
set -e
case " $* " in *" --pack "*) exec python3 "$(dirname "$0")/vkl-build.py" "$@" ;; esac      # packed plugins
SRCS=""; OUT=""
while [ $# -gt 0 ]; do
    case "$1" in
        -o)     OUT="$2"; shift ;;
        *.vkl)  OUT="$1" ;;
        *.c)    SRCS="$SRCS $1" ;;
        *)      echo "unknown argument: $1"; exit 1 ;;
    esac
    shift
done
[ -n "$SRCS" ] || { echo "usage: $0 plugin.c [more.c ...] [-o out.vkl]"; exit 1; }
FIRST=${SRCS# }; FIRST=${FIRST%% *}
DIR=$(cd "$(dirname "$0")" && pwd)
OUT="${OUT:-${FIRST%.c}.vkl}"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
OBJS=""; N=0
for SRC in $SRCS; do
    N=$((N + 1))
    gcc -m32 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables \
        -fcf-protection=none -mno-sse -mno-mmx -nostdlib -Os -Wall -ffunction-sections -fdata-sections \
        -I"$DIR/include" -I"$(dirname "$SRC")" -c "$SRC" -o "$TMP/p$N.o"
    OBJS="$OBJS $TMP/p$N.o"
done
ld -m elf_i386 -T "$DIR/vkl.ld" --gc-sections --no-warn-rwx-segments $OBJS -o "$TMP/p.elf" 2>/dev/null || \
ld -m elf_i386 -T "$DIR/vkl.ld" --gc-sections $OBJS -o "$TMP/p.elf"
objcopy -O binary -j .vkhdr -j .text -j .rodata -j .data -j .vkend "$TMP/p.elf" "$OUT"
python3 "$DIR/tools/vkl-check.py" "$OUT" --elf "$TMP/p.elf"
