#!/usr/bin/env python3
"""Which parts belong to which joint, if a part is judged whole and the joint
takes the part of its own bones that reaches nearest."""
import sys
from collections import Counter

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

CLOUD = "/tmp/up/ib/frame.bin"
res = bb.build(CLOUD, 2.0, 5.0, 2.0, 0.0, 0.5, False)
bones = res["members"]
byid = {b["id"]: b for b in bones}
hw = res["_hw_pts"]
owner = res["_hw_owner"]
part = res["_hw_part"]
joints = res["joints"]
n, cloud = bb.read_cloud(CLOUD)
bid = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
pid_all = bb.read_bone_ids("/tmp/up/ib/frame.part.bin", n)

# every part, whole: its points (from the frame), and whose points they are
part_pts = {}
for i, p in enumerate(pid_all):
    part_pts.setdefault(p, []).append(cloud[i])
own = {}
for i, (p, o) in enumerate(zip(part, owner)):
    own.setdefault(p, Counter())[o] += 1
part_bone = {p: c.most_common(1)[0][0] for p, c in own.items()}
bone_parts = {}
for p, b in part_bone.items():
    bone_parts.setdefault(b, set()).add(p)

# the bone meshes are parts too: a part whose points carry a bone id
bone_mesh = {}
for i, p in enumerate(pid_all):
    if bid[i] > 0:
        bone_mesh.setdefault(bid[i], set()).add(p)

def reach(j):
    r = 0.0
    for b in j["bones"]:
        m = byid[b]
        for e in ("head", "tail"):
            r = max(r, bb.dist3(m[e], j["at"]) + m["thickness"])
    return r

bare = [j for j in joints if j["type"] == "bare"]
print("joints %d  bare %d" % (len(joints), len(bare)))
print("\n%-4s %-5s %-28s %-6s %-6s %s" % ("idx", "kind", "bones(group)", "reach", "gap",
                                          "nearest own parts: dist points"))
for j in bare:
    cands = []
    for b in j["bones"]:
        for p in bone_parts.get(b, ()):
            d = min(bb.dist3(q, j["at"]) for q in part_pts[p])
            cands.append((d, p, len(part_pts[p]), "hw"))
    cands.sort()
    gl = " ".join("%d:%s" % (b, byid[b]["group"]) for b in j["bones"][:6])
    print("%-4d %-5s %-28s %-6.3f %-6s %s"
          % (joints.index(j), j["kind"], gl, reach(j),
             ("%.3f" % j["gap"]) if j.get("gap") is not None else "-",
             "  ".join("d%.3f p%d n%d%s" % c for c in cands[:3])))

for tag, use_mesh in (("hardware parts only", False), ("hardware + bone meshes", True)):
    fixed = 0
    without = []
    for j in bare:
        R = reach(j)
        ok = False
        for b in j["bones"]:
            for p in bone_parts.get(b, ()):
                if min(bb.dist3(q, j["at"]) for q in part_pts[p]) <= R:
                    ok = True
        if not ok and use_mesh:
            for b in j["bones"]:
                for p in bone_mesh.get(b, ()):
                    if min(bb.dist3(q, j["at"]) for q in part_pts[p]) <= R:
                        ok = True
        fixed += ok
        if not ok:
            without.append(" ".join(str(b) for b in j["bones"]))
    print("\n%s: %d of %d bare joints get a part inside their own reach; %d left: %s"
          % (tag, fixed, len(bare), len(without), "; ".join(without)))
print("parts total %d  hardware-owned %d" % (len(part_pts), len(part_bone)))
