#!/bin/sh
# Build every .py in the repo with the Drygon Python lane.
# usage: sh .dgwork/sweep_all.sh [tag]
set -u
ROOT=/workspace/chats/8fb3092fac3b51b14e813c17/artifacts/hnsw-ge-live
W=/workspace/chats/8fb3092fac3b51b14e813c17/.dgwork
CCDG=$W/drygon.x64
TAG=${1:-all}
OUT=$W/sweep-$TAG
rm -rf "$OUT"; mkdir -p "$OUT"

ok=0; tlfail=0; cfail=0; lfail=0; n=0
: > "$OUT/undef.txt"
: > "$OUT/warn.txt"
for src in $(find "$ROOT" -name '*.py' | sort); do
    n=$((n+1))
    name=$(printf '%s' "$src" | sed "s|$ROOT/||; s|/|__|g; s|\.py$||")
    cp "$src" "$OUT/$name.pyx"
    if ! timeout 120 "$CCDG" --translate py c "$OUT/$name.pyx" "$OUT/$name.c" > "$OUT/$name.tr" 2>&1; then
        echo "TL-FAIL $name :: $(tail -n 2 "$OUT/$name.tr" | tr '\n' ' ')"
        cat "$OUT/$name.tr" | sed -n 's/^drygon: warning: //p' >> "$OUT/warn.txt"
        tlfail=$((tlfail+1)); continue
    fi
    sed -n 's/^drygon: warning: //p' "$OUT/$name.tr" >> "$OUT/warn.txt"
    if "$CCDG" --target=x64 "$OUT/$name.c" -o "$OUT/$name.elf" > "$OUT/$name.cf" 2>&1 && [ -s "$OUT/$name.elf" ]; then
        ok=$((ok+1)); echo "OK      $name"
    else
        echo "CF-FAIL $name :: $(grep -m1 -i 'error\|unsupported\|unresolved' "$OUT/$name.cf" | tr '\n' ' ' | cut -c1-150)"
        cfail=$((cfail+1))
    fi
done
echo "SUMMARY files=$n ok=$ok translate-fail=$tlfail c-fail=$cfail link-fail=$lfail"
echo "== undefined symbols by count"
sort "$OUT/undef.txt" | uniq -c | sort -rn | head -40
echo "== translator warnings"
sort "$OUT/warn.txt" | uniq -c | sort -rn | head -20
