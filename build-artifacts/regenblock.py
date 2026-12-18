#!/usr/bin/env python3
"""Replace the measured block in the README with one run of the tool."""
import subprocess
import sys

repo = "/workspace/chats/8fb3092fac3b51b14e813c17/artifacts/hnsw-ge-live"
out = subprocess.run([sys.executable, repo + "/tools/skeleton-harness/build_bones.py",
                      "/tmp/up/ib/frame.bin", "--out", "/tmp/up/ib/check.json"],
                     capture_output=True, text=True)
if out.returncode != 0:
    print(out.stdout, out.stderr)
    sys.exit(out.returncode)
lines = [l for l in out.stdout.splitlines() if not l.startswith("wrote ")]
path = repo + "/tools/skeleton-harness/README.md"
md = open(path).read().split("\n")
# line-based: fenced block = the lines between two fence lines
start = None
for i, line in enumerate(md):
    if line.strip().startswith("```"):
        if start is None:
            start = i
        else:
            if md[start + 1].startswith("cloud frame.bin"):
                md[start + 1:i] = lines
                open(path, "w").write("\n".join(md))
                print("block replaced: %d lines" % len(lines))
                sys.exit(0)
            start = None
print("no block found")
sys.exit(1)
