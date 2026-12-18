#!/bin/sh
# Measure one AArch64 drygon compiler on this x86-64 host through qemu.
# usage: sh build-artifacts/lane.sh <compiler.elf> <tag>
set -u
Q=/tmp/q/qemu-aarch64-static
CC=$1
TAG=$2
ROOT=/workspace/chats/8fb3092fac3b51b14e813c17/artifacts/hnsw-ge-live
OUT=/tmp/up/lane-$TAG
rm -rf "$OUT"; mkdir -p "$OUT"

echo "== repro lane ($TAG)"
compared=0; agreed=0; disagreed=0; failed=0
for src in "$ROOT"/toolchain/drygon/repro/[0-9]*.c; do
    name=$(basename "$src" .c)
    case "$name" in 12_*|17_*) continue ;; esac
    if ! $Q "$CC" "$src" -o "$OUT/$name.dry" > "$OUT/$name.derr" 2>&1; then
        echo "  $name COMPILE FAIL: $(tail -n 3 "$OUT/$name.derr" | tr '\n' ' ')"
        failed=$((failed+1)); continue
    fi
    $Q "$OUT/$name.dry" > "$OUT/$name.dryout" 2>&1
    cc -std=c99 -O2 "$src" -o "$OUT/$name.cc" -lm 2>/dev/null || { echo "  $name cc fail"; continue; }
    "$OUT/$name.cc" > "$OUT/$name.ccout" 2>&1
    compared=$((compared+1))
    if cmp -s "$OUT/$name.dryout" "$OUT/$name.ccout"; then
        agreed=$((agreed+1))
    else
        disagreed=$((disagreed+1))
        echo "  $name DISAGREE"
        diff -u "$OUT/$name.ccout" "$OUT/$name.dryout" | sed -n '3,10p' | sed 's/^/     /'
    fi
done
echo "  repro: compared $compared agree $agreed disagree $disagreed compile-fail $failed"

echo "== engine lane ($TAG)"
if $Q "$CC" "$ROOT/src/native/studio_unity_drygon.c" -I "$ROOT/src/native/drygon_inc" -I "$ROOT/src/native" -I "$ROOT" -o "$OUT/studio.drygon" > "$OUT/build.log" 2>&1; then
    echo "  build ok: $(stat -c%s "$OUT/studio.drygon") bytes"
    $Q "$OUT/studio.drygon" selftest > "$OUT/selftest.log" 2>&1
    echo "  selftest exit $?"
    grep -E "FAIL|ALL PASS|checks" "$OUT/selftest.log" | tail -8
else
    echo "  build FAILED"; tail -n 12 "$OUT/build.log" | sed 's/^/   /'
fi
