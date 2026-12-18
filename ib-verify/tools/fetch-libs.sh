#!/usr/bin/env bash
# Vendor the shared libraries Chromium needs into ./sysroot, without root: read the archive
# paths from apt's package lists, fetch the .deb files, and unpack them side by side.
set -u
cd "$(dirname "$0")"
mkdir -p debs sysroot pkgs.list

PKGS="libnss3 libnspr4 libatk1.0-0t64 libatk-bridge2.0-0t64 libcups2t64 libdrm2 libxkbcommon0 \
libxcomposite1 libxdamage1 libxfixes3 libxrandr2 libgbm1 libasound2t64 libpango-1.0-0 libcairo2 \
libatspi2.0-0 libglib2.0-0t64 libx11-6 libxcb1 libxext6 libdbus-1-3 libexpat1 libbsd0 libmd0 \
libxau6 libxdmcp6 libpng16-16 libpixman-1-0 libfreetype6 libfontconfig1 libharfbuzz0b libdatrie1 \
libthai0 libfribidi0 libgraphite2-3 libwayland-client0 libwayland-server0 libxrender1 libxi6 \
libxtst6 libxcb-render0 libxcb-shm0 libxcb-glx0 libxcb-shape0 libxcb-xfixes0 libxcb-sync1 \
libxcb-present0 libxcb-dri2-0 libxcb-dri3-0 libxcb-xkb1 libxkbcommon-x11-0 libepoxy0 libgbm1 \
libwayland-egl1 libegl1 libgl1 libglx0 libglvnd0 libthai-data libpcre2-8-0 libselinux1"

echo "resolving dependencies..."
apt-cache depends --recurse --no-recommends --no-suggests --no-conflicts --no-breaks \
  --no-replaces --no-enhances $PKGS 2>/dev/null | grep -E "^[a-z0-9]" | sort -u > pkgs.list/all.txt
echo "packages: $(wc -l < pkgs.list/all.txt)"

: > pkgs.list/urls.txt
while read -r name; do
  [ -z "$name" ] && continue
  case "$name" in
    libc6|libc6-dev|libgcc-s1|libstdc++6|libc-bin|base-files|dpkg|debconf|libselinux1|libpcre2-8-0|zlib1g|libbz2-1.0) continue ;;
  esac
  file=$(apt-cache show "$name" 2>/dev/null | grep -m1 '^Filename:' | awk '{print $2}')
  [ -n "${file:-}" ] && echo "http://archive.ubuntu.com/ubuntu/$file" >> pkgs.list/urls.txt
done < pkgs.list/all.txt

sort -u pkgs.list/urls.txt -o pkgs.list/urls.txt
echo "urls: $(wc -l < pkgs.list/urls.txt)"
cat pkgs.list/urls.txt | xargs -P 8 -n 1 -I{} sh -c 'cd debs && curl -sS -O "{}" || echo "fail {}"'

echo "downloaded: $(ls debs/*.deb 2>/dev/null | wc -l) debs"
for d in debs/*.deb; do dpkg-deb -x "$d" sysroot 2>/dev/null; done
echo "=== still missing for chrome ==="
BIN=$(ls -d "$HOME"/.cache/ms-playwright/chromium-*/chrome-linux/chrome | head -1)
LD_LIBRARY_PATH="$PWD/sysroot/usr/lib/x86_64-linux-gnu:$PWD/sysroot/lib/x86_64-linux-gnu" ldd "$BIN" 2>/dev/null | grep "not found" | sort -u
