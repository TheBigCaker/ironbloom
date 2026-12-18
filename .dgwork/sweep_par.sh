#!/bin/sh
# Build every .py in the repo with the Drygon Python lane, N files at a time.
# usage: sh .dgwork/sweep_par.sh [tag] [jobs]
set -u
ROOT=/workspace/chats/8fb3092fac3b51b14e813c17/artifacts/hnsw-ge-live
W=/workspace/chats/8fb3092fac3b51b14e813c17/.dgwork
CCDG=$W/drygon.x64
TAG=${1:-all}
J=${2:-6}
OUT=$W/sweep-$TAG
mkdir -p "$OUT"
: > "$OUT/warn.txt"
: > "$OUT/result.txt"

# one file, fully: translate, then build the C with Drygon.
one() {
    src="$1"
    name=$(printf '%s' "$src" | sed "s|$ROOT/||; s|/|__|g; s|\.py$||")
    cp "$src" "$OUT/$name.pyx"
    if ! timeout 300 "$CCDG" --translate py c "$OUT/$name.pyx" "$OUT/$name.c" > "$OUT/$name.tr" 2>&1; then
        echo "TL-FAIL $name :: $(tail -n 2 "$OUT/$name.tr" | tr '\n' ' ')" >> "$OUT/result.txt"
        return
    fi
    if "$CCDG" --target=x64 "$OUT/$name.c" -o "$OUT/$name.elf" > "$OUT/$name.cf" 2>&1 && [ -s "$OUT/$name.elf" ]; then
        echo "OK      $name" >> "$OUT/result.txt"
    else
        echo "CF-FAIL $name :: $(grep -m1 -i 'error\|unsupported\|unresolved' "$OUT/$name.cf" | tr '\n' ' ' | cut -c1-160)" >> "$OUT/result.txt"
    fi
}
export -f one 2>/dev/null || true
export ROOT W CCDG OUT

find "$ROOT" -name '*.py' | sort > "$OUT/files.txt"
# xargs runs each file in its own shell; `one` is defined in this script, so
# inline it with sh -c instead of exporting a function.
xargs -a "$OUT/files.txt" -n 1 -P "$J" sh -c '
    src="$1"
    name=$(printf "%s" "$src" | sed "s|$ROOT/||; s|/|__|g; s|\.py$||")
    cp "$src" "$OUT/$name.pyx"
    if ! timeout 300 "$CCDG" --translate py c "$OUT/$name.pyx" "$OUT/$name.c" > "$OUT/$name.tr" 2>&1; then
        echo "TL-FAIL $name :: $(tail -n 2 "$OUT/$name.tr" | tr "\n" " ")" >> "$OUT/result.txt"
        exit 0
    fi
    sed -n "s/^drygon: warning: //p" "$OUT/$name.tr" >> "$OUT/warn.txt"
    if "$CCDG" --target=x64 "$OUT/$name.c" -o "$OUT/$name.elf" > "$OUT/$name.cf" 2>&1 && [ -s "$OUT/$name.elf" ]; then
        echo "OK      $name" >> "$OUT/result.txt"
    else
        echo "CF-FAIL $name :: $(grep -m1 -i "error\|unsupported\|unresolved" "$OUT/$name.cf" | tr "\n" " " | cut -c1-160)" >> "$OUT/result.txt"
    fi
' _
echo "SUMMARY tag=$TAG jobs=$J files=$(wc -l < "$OUT/files.txt") ok=$(grep -c '^OK' "$OUT/result.txt") tl-fail=$(grep -c '^TL-FAIL' "$OUT/result.txt") c-fail=$(grep -c '^CF-FAIL' "$OUT/result.txt")"
