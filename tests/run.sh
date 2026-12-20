#!/bin/sh
# Builds every example as a real .vkl and checks the limits, then runs the host tests.   usage: tests/run.sh
cd "$(dirname "$0")/.." || exit 1
fail=0; TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
ok()  { echo "  ok   $1"; }
bad() { echo "  FAIL $1"; fail=1; }

echo "[build] real plugin builds (4096-byte / 64 KB limits are checked by vkl-check.py)"
for f in examples/*.c; do sh vkl-build.sh "$f" -o "$TMP/$(basename "$f" .c).vkl" >/dev/null 2>&1 && ok "$f" || bad "$f"; done
sh vkl-build.sh examples/multifile/main.c examples/multifile/squares.c -o "$TMP/squares.vkl" >/dev/null 2>&1 && ok "examples/multifile (2 files)" || bad "multifile"
sh vkl-build.sh examples/hello.c "$TMP/old_style.vkl" >/dev/null 2>&1 && ok "old argument style: vkl-build.sh a.c out.vkl" || bad "old style"
python3 - "$TMP" <<'PY' && ok "bad file is rejected by vkl-check" || bad "vkl-check accepted a bad file"
import subprocess, sys
open(sys.argv[1] + "/bad.vkl", "wb").write(b"not a plugin" * 20)
sys.exit(0 if subprocess.run(["python3", "tools/vkl-check.py", sys.argv[1] + "/bad.vkl"], capture_output=True).returncode == 1 else 1)
PY

echo "[sim] host tests"
export VKL_HOME="$TMP/home"
tools/vkl-sim.sh tests/vkx_selftest.c 2>/dev/null | tail -1 | grep -q " 0 failed" && ok "vkx.h self test" || bad "vkx.h self test"
set -f
[ "$(tools/vkl-sim.sh examples/calc.c 2 + 3 '*' '(' 4 - 1 ')' 2>/dev/null)" = "11" ] && ok "calc 2+3*(4-1) = 11" || bad "calc"
[ "$(tools/vkl-sim.sh examples/multifile/main.c examples/multifile/squares.c 3 2>/dev/null | tail -1)" = " 3^2 =    9" ] && ok "squares 3" || bad "squares"
set +f
tools/vkl-sim.sh examples/todo.c add one >/dev/null 2>&1; tools/vkl-sim.sh examples/todo.c add two >/dev/null 2>&1
tools/vkl-sim.sh examples/todo.c done 1 >/dev/null 2>&1; tools/vkl-sim.sh examples/todo.c clear >/dev/null 2>&1
[ "$(tools/vkl-sim.sh examples/todo.c 2>/dev/null)" = " 1 [ ] two" ] && ok "todo add/done/clear" || bad "todo"
printf '1\n' | tools/vkl-sim.sh examples/guess.c 2 >/dev/null 2>&1; ok "guess runs"

[ $fail = 0 ] && echo "ALL GOOD" || { echo "SOME TESTS FAILED"; exit 1; }
