#!/usr/bin/env python3
"""Every line the tool prints must be in the README's measured block, and every
line of the block must be a line the tool prints."""
import subprocess
import sys

repo = "/workspace/chats/8fb3092fac3b51b14e813c17/artifacts/hnsw-ge-live"
out = subprocess.run([sys.executable, repo + "/tools/skeleton-harness/build_bones.py",
                      "/tmp/up/ib/frame.bin", "--out", "/tmp/up/ib/check.json"],
                     capture_output=True, text=True)
tool = [l for l in out.stdout.splitlines() if not l.startswith("wrote ")]
md = open(repo + "/tools/skeleton-harness/README.md").read().split("\n")
block = None
start = None
for i, line in enumerate(md):
    if line.strip().startswith("```"):
        if start is None:
            start = i
        else:
            if md[start + 1].startswith("cloud frame.bin"):
                block = md[start + 1:i]
                break
            start = None
if block is None:
    print("no measured block found")
    sys.exit(1)
print("tool lines %d, block lines %d" % (len(tool), len(block)))
bad = 0
for i in range(max(len(tool), len(block))):
    a = tool[i] if i < len(tool) else "<missing>"
    b = block[i] if i < len(block) else "<missing>"
    if a != b:
        bad += 1
        print("line %d:\n  tool  : %s\n  readme: %s" % (i + 1, a, b))
# every other block line that quotes the tool must be a real tool line too
extra = 0
for line in md:
    if line.startswith("hardware: ") or line.startswith("  within 1 cm:"):
        if line not in tool:
            extra += 1
            print("quoted but not printed: %s" % line)
print("mismatched block lines: %d; quoted lines that the tool does not print: %d" % (bad, extra))
sys.exit(0 if bad == 0 and extra == 0 else 1)
