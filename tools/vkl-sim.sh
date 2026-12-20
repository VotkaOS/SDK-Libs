#!/bin/sh
# usage: tools/vkl-sim.sh plugin.c [more.c ...] [args...]    runs the plugin on this computer (see vkl-sim.c)
#        the leading *.c arguments are the plugin's source files, everything after them is passed to the plugin
# env:   VKL_HOME=dir  where "~/file" lives (default ./vkl-home)     CC=compiler (default cc)
set -e
SRC="$1"; [ -n "$SRC" ] || { echo "usage: $0 plugin.c [more.c ...] [args...]"; exit 1; }
shift
EXTRA=""
while [ $# -gt 0 ]; do
    case "$1" in *.c) EXTRA="$EXTRA $(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; shift ;; *) break ;; esac
done
DIR=$(cd "$(dirname "$0")/.." && pwd)
ABS="$(cd "$(dirname "$SRC")" && pwd)/$(basename "$SRC")"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
${CC:-cc} -std=gnu11 -Wall -Wextra -Wno-unused-parameter -O1 -DVKL_SIM -DPLUGIN="\"$ABS\"" \
    -I"$DIR/include" -I"$(dirname "$ABS")" "$DIR/tools/vkl-sim.c" $EXTRA -o "$TMP/sim"
"$TMP/sim" "$@"
