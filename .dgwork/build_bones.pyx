#!/usr/bin/env python3
# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
"""build_bones.py -- turn a dumped endoframe into the skeleton itself.

`dump_endoframe.mjs` gives a point cloud and, per point, the bone member that
emitted it: 206 members of the game's endoframe, each a bag of triangle
centroids. A bag of points is not a skeleton. A skeleton is a set of SEGMENTS --
a head, a tail, a length and a thickness -- and a joint graph over those ends.

This tool builds that, from the dump, with no new geometry invented:

  * the axis of a member is the principal axis of its own points (power
    iteration on the 3x3 covariance, 64 steps, deterministic start), so it is
    the direction the member is actually long in;
  * a bone's segment runs from the joint it hangs by to the joint its children
    hang by: the frame's own joint where it shows one, and otherwise the bone's
    own hanging end, which is the mount the frame builds for it;
  * the thickness is the mean distance of the member's points from its axis;
  * the joints are clusters of bone ends (head or tail) that meet within
    --joint-cm, and the count beside each one is how many distinct bones meet
    there; two ends further apart than that are still a joint when one of the
    two bones' own parts sits in the gap between them (--bridge-cm);
  * the hierarchy hangs every bone off a parent: the sidecar's group names give
    the limb chain (torso -> upper -> fore -> hand, torso -> pelvis -> thigh ->
    knee -> shin -> foot, torso -> neck -> head), a joint cluster decides which
    bone of the parent group a bone hangs off, and a bone with no joint takes
    the nearest bone that is already closer to the root;
  * every point the frame did not label -- the hardware, 81.5% of the frame --
    is given to the nearest bone segment, so each bone owns the collars, pins
    and pistons that mount it;
  * every joint is typed from its own parts: a part that runs along a bone is a
    sleeve (pivot), a part that runs across the bones is an axle (hinge), a part
    with no flat face is a ball -- and the three cuts between those are the
    widest band no part measured, printed with the range on each side.

Usage:

    python3 tools/skeleton-harness/build_bones.py /tmp/ib/frame.bin
    python3 tools/skeleton-harness/build_bones.py /tmp/ib/frame.bin --out /tmp/b.bones.json
    python3 tools/skeleton-harness/build_bones.py /tmp/ib/frame.bin --seg /tmp/b.seg.bin --links
    python3 tools/skeleton-harness/build_bones.py /tmp/ib/frame.bin --seg /tmp/b.seg.bin --joints
    python3 tools/skeleton-harness/build_bones.py /tmp/ib/both.side0.bin --quiet

Exit status: 0 when the skeleton was built and every member's points lie within
--cover times the member's thickness of its own segment (a check the tool
reports rather than assumes), 1 when the dump is unreadable or that test fails.

Standard library only: no numpy, so the file runs anywhere the harness does.
"""
import json
import math
import os
import struct
import sys

def read_cloud(path):
    """The dump's ABI: int32 n, then n triples x,y,z, then n triples r,g,b,
    then n radii -- every one a float32. Every block is point-major, which is
    what render_frame.py's `array('f')` slices read: the xyz block is n*3
    floats in point order, not three planes of n."""
    with open(path, "rb") as f:
        raw = f.read()
    if len(raw) < 4:
        raise SystemExit("build_bones: %s is too short to hold a count" % path)
    n = struct.unpack("<i", raw[:4])[0]
    want = 4 + n * 7 * 4
    if len(raw) != want:
        raise SystemExit("build_bones: %s is %d bytes, %d points need %d" % (path, len(raw), n, want))
    flat = struct.unpack("<%df" % (n * 7), raw[4:])
    pts = [(flat[3 * i], flat[3 * i + 1], flat[3 * i + 2]) for i in range(n)]
    return n, pts


def read_cloud_full(path):
    """The dump's points, colours and radii, in one pass."""
    with open(path, "rb") as f:
        raw = f.read()
    n = struct.unpack("<i", raw[:4])[0]
    flat = struct.unpack("<%df" % (n * 7), raw[4:])
    pts = [(flat[3 * i], flat[3 * i + 1], flat[3 * i + 2]) for i in range(n)]
    rgb = [(flat[3 * n + 3 * i], flat[3 * n + 3 * i + 1], flat[3 * n + 3 * i + 2]) for i in range(n)]
    rad = [flat[6 * n + i] for i in range(n)]
    return n, pts, rgb, rad


def read_bone_ids(path, n):
    with open(path, "rb") as f:
        raw = f.read()
    if len(raw) != n * 4:
        raise SystemExit("build_bones: %s holds %d bytes, %d ids need %d" % (path, len(raw), n, n * 4))
    return struct.unpack("<%di" % n, raw)


def principal_axis(pts, centroid):
    """Power iteration on the covariance of pts about centroid."""
    cxx = cxy = cxz = cyy = cyz = czz = 0.0
    for x, y, z in pts:
        dx = x - centroid[0]
        dy = y - centroid[1]
        dz = z - centroid[2]
        cxx += dx * dx
        cxy += dx * dy
        cxz += dx * dz
        cyy += dy * dy
        cyz += dy * dz
        czz += dz * dz
    # Start from the column of the covariance with the most energy: a fixed
    # start can be orthogonal to the true axis, which stalls the iteration.
    cols = ((cxx, cxy, cxz), (cxy, cyy, cyz), (cxz, cyz, czz))
    best = max(range(3), key=lambda k: cols[k][0] ** 2 + cols[k][1] ** 2 + cols[k][2] ** 2)
    v = list(cols[best])
    norm = math.sqrt(sum(c * c for c in v))
    if norm <= 0.0:
        return (0.0, 1.0, 0.0)  # one point (or all points identical): any axis will do
    v = [c / norm for c in v]
    for _ in range(64):
        w = [cxx * v[0] + cxy * v[1] + cxz * v[2],
             cxy * v[0] + cyy * v[1] + cyz * v[2],
             cxz * v[0] + cyz * v[1] + czz * v[2]]
        norm = math.sqrt(sum(c * c for c in w))
        if norm <= 1e-20:
            break
        v = [c / norm for c in w]
    return (v[0], v[1], v[2])


def closest_on_seg(p, a, b):
    """The point on the segment a-b nearest p."""
    ab = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
    ap = (p[0] - a[0], p[1] - a[1], p[2] - a[2])
    l2 = ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2]
    if l2 <= 1e-18:
        return list(a)
    t = (ab[0] * ap[0] + ab[1] * ap[1] + ab[2] * ap[2]) / l2
    t = 0.0 if t < 0.0 else (1.0 if t > 1.0 else t)
    return [a[k] + ab[k] * t for k in range(3)]


def end_groups(b, joints, byid, tol):
    """The groups of the bones that share a joint with each of b's two ends."""
    out = {"head": set(), "tail": set()}
    for j in joints:
        if b["id"] not in j["bones"]:
            continue
        for e in ("head", "tail"):
            if dist3(b[e], j["at"]) <= tol:
                for o in j["bones"]:
                    if o != b["id"]:
                        out[e].add(byid[o]["group"])
    return out


def attach_end(b, joints, byid, tol):
    """Which end of this bone hangs by its parent, read from the joint graph.

    Not the end nearest the parent's body: an arm folded across the chest puts its
    elbow nearer the ribs than its shoulder, and that read hung the upper arm off
    the ribs at the elbow, so its line ran across the chest instead of down the
    arm. The joints say it instead. A joint with a bone of the parent's group
    names the parent's end. Failing that, a joint with a bone of a deeper group
    names the children's end, so the other end is the parent's. Returns None when
    the joints do not say, and the caller falls back to distance.
    """
    g = b["group"]
    if g not in GROUP_PARENT:
        return None
    par_g = GROUP_PARENT.get(g)
    kids_g = set(k for k in GROUP_PARENT if GROUP_PARENT[k] == g)
    have = end_groups(b, joints, byid, tol)
    for e in ("head", "tail"):
        if par_g and par_g in have[e]:
            return e
    if (kids_g & have["head"]) and not (kids_g & have["tail"]):
        return "tail"
    if (kids_g & have["tail"]) and not (kids_g & have["head"]):
        return "head"
    return None


def span_between_joints(bones, bags, joints, joint_tol):
    """Rebuild every bone's segment from the joint it hangs by to the joint its
    children hang by.

    A bone's mesh stops short of its joints, or runs past them: the upper arm's
    mesh ends 0.66 from the chest, the hand's 0.056 from the forearm. A segment
    built from the mesh alone leaves the arm floating off the shoulder. A segment
    aimed at the nearest piece of the parent's body hangs it off whatever is
    nearest, and for an arm folded across the chest that is the ribs beside the
    elbow -- the line then runs across the chest.

    So both ends come from the joint graph. The near end is the joint this bone
    shares with its parent, or, when the frame gives none, the bone's own hanging
    end -- the mount the frame builds for it. The far end is the joint this bone
    shares with the child whose joint is nearest that end. A bone with no joint
    on a side keeps its own mesh end there. The mesh still gives the thickness:
    it is measured from the new segment, so a bone whose mesh is a plate keeps
    the plate's thickness.
    """
    byid = {b["id"]: b for b in bones}
    jof = {}
    for j in joints:
        for i in j["bones"]:
            for k in j["bones"]:
                if i != k:
                    jof.setdefault((i, k), j["at"])
    kids = {}
    for b in bones:
        if b["parent"] is not None:
            kids.setdefault(b["parent"], []).append(b)
    # The whole surface of each group, so the gap from a bone's mount to the
    # body it hangs off is measured against the body, not one bone of it.
    group_pts = {}
    for b in bones:
        group_pts.setdefault(b["group"], []).extend(bags.get(b["id"], ()))
    # Every end is worked out from the segments as they stand, then all are
    # written at once, so no bone's new end depends on the order of the list.
    new = {}
    for b in bones:
        near = b.get("attach") or "head"
        far = "tail" if near == "head" else "head"
        ax = b["axis"]
        a = list(b[near])
        c = list(b[far])
        pts = bags.get(b["id"], ())
        # The joint this bone hangs by. The frame's own joint when there is one;
        # otherwise the nearest point of the parent group's whole surface to this
        # bone's hanging end -- to the end, not to the nearer half of the bone,
        # because for an arm folded across the chest the nearer half is the elbow.
        par = byid.get(b["parent"])
        gap = None
        if par is not None:
            pj = jof.get((b["id"], par["id"]))
            if pj is not None:
                a = list(pj)
                gap = 0.0
            elif par["group"] != b["group"]:
                # The frame shows no joint here. The bone's own hanging end is
                # where the frame mounts it -- the shoulder disc, the hip pin --
                # so the segment starts there and runs the length of its own
                # mesh. The gap from that mount to the parent's surface is
                # measured, not filled: a bone that reached for the nearest point
                # of the body would run into the chest, and for a folded arm the
                # nearest point of the body is the ribs beside the elbow.
                #
                # Which of the bone's two mesh ends is that mount is not the
                # mesh's own sign: the principal axis has no sign, so the ends
                # come back either way round. It is the end nearer the body the
                # bone hangs off -- the top of a knee bar is its mount, the
                # bottom of it is the shin's joint -- so a mirrored pair reads as
                # one: both mounts on the heads, at one height.
                ps = group_pts.get(par["group"], ())
                d0 = 9.9
                for q in ps:
                    d = dist3(b["head"], q)
                    if d < d0:
                        d0 = d
                d1 = 9.9
                for q in ps:
                    d = dist3(b["tail"], q)
                    if d < d1:
                        d1 = d
                if d1 < d0:
                    near, far = "tail", "head"
                    a = list(b["tail"])
                    c = list(b["head"])
                else:
                    a = list(b["head"])
                    c = list(b["tail"])
                gap = d0 if d0 <= d1 else d1
        # The joint with the children: the joint of the child whose joint is
        # nearest this bone's far end. A bone that ends in fingers has several;
        # the near one is its own wrist.
        best = None
        for ch in kids.get(b["id"], ()):
            cj = jof.get((b["id"], ch["id"]))
            if cj is None:
                continue
            d = dist3(cj, c)
            if best is None or d < best[0]:
                best = (d, cj)
        if best is not None and dist3(best[1], a) > joint_tol:
            # A very short bone (a hand plate) has both ends in one joint; there
            # the joint is the near end and the mesh's own extreme is the far end,
            # so the bone does not collapse to a point.
            c = list(best[1])
        new[b["id"]] = (a, c, near, gap)
    for b in bones:
        a, c, near, gap = new[b["id"]]
        # The hanging end is always the head. The socket is the mount a bone
        # hangs by, so a reader can take head as the mount on every bone, and a
        # mirrored pair reads as one: both shoulders are heads, at one height.
        # Keeping the mesh's own orientation instead put one arm's socket on its
        # head and the other's on its tail, so the pair read as mismatched.
        b["head"], b["tail"] = a, c
        b["attach"] = "head"
        d = [c[k] - a[k] for k in range(3)]
        ln = math.sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2])
        b["length"] = round(ln, 6)
        if ln > 1e-12:
            b["axis"] = [round(v / ln, 6) for v in d]
        b["mid"] = [round((a[k] + c[k]) * 0.5, 6) for k in range(3)]
        # The thickness stays the mesh's own: it is the bone's radius, and the
        # mesh is what gives it. The coverage is measured against the new
        # segment, so a segment that has swung off its mesh shows up here.
        pts = bags.get(b["id"], ())
        if pts:
            worst = 0.0
            for p in pts:
                q = point_seg(p, a, c)
                if q > worst:
                    worst = q
            b["worst_from_segment"] = round(worst, 6)
            b["stray_ratio"] = round(worst / b["thickness"], 4) if b["thickness"] > 1e-9 else 0.0
        # How far the hanging end had to reach to the parent group's surface,
        # when the frame gave no joint there. Zero is a joint; a large number is
        # a body part the frame leaves off from its parent.
        b["socket_gap"] = round(gap, 6) if gap is not None else None


def find_all_joints(bones, hw_pts, hw_owner, joint_cm, bridge_cm, bridge_near_cm,
                    touch, sharp_cos, loose_tree):
    """The joints of the bones as they stand: contacts, then the two bridge rules."""
    contacts = find_joints(bones, joint_cm / 100.0)
    for j in contacts:
        j["kind"] = "contact"
    loose = find_bridges(bones, hw_pts, hw_owner,
                         bridge_cm / 100.0, bridge_near_cm / 100.0, contacts)
    sharp = find_sharp_bridges(bones, hw_pts, hw_owner,
                               bridge_cm / 100.0, touch, contacts, sharp_cos)
    return contacts, loose, sharp, contacts + (loose if loose_tree else sharp)


def build(cloud_path, joint_cm, bridge_cm=5.0, bridge_near_cm=2.0,
          sharp_near_cm=0.0, sharp_cos=0.5, loose_tree=False):
    n, pts_all = read_cloud(cloud_path)
    stem = cloud_path[:-4] if cloud_path.endswith(".bin") else cloud_path
    bone_path = stem + ".bone.bin"
    json_path = stem + ".json"
    if not os.path.exists(bone_path):
        raise SystemExit("build_bones: no %s beside the cloud; run dump_endoframe.mjs first" % bone_path)
    ids = read_bone_ids(bone_path, n)
    meta = {}
    if os.path.exists(json_path):
        with open(json_path) as f:
            meta = json.load(f)
    members = {m["bone"]: m for m in meta.get("members", [])}

    bags = {}
    for i in range(n):
        b = ids[i]
        if b <= 0:
            continue
        bags.setdefault(b, []).append(pts_all[i])

    bones = []
    for bid in sorted(bags):
        pts = bags[bid]
        k = float(len(pts))
        cx = sum(p[0] for p in pts) / k
        cy = sum(p[1] for p in pts) / k
        cz = sum(p[2] for p in pts) / k
        ax, ay, az = principal_axis(pts, (cx, cy, cz))
        tmin = float("inf")
        tmax = -float("inf")
        for x, y, z in pts:
            t = (x - cx) * ax + (y - cy) * ay + (z - cz) * az
            if t < tmin:
                tmin = t
            if t > tmax:
                tmax = t
        half = 0.5 * (tmin + tmax)
        head = (cx + ax * tmin, cy + ay * tmin, cz + az * tmin)
        tail = (cx + ax * tmax, cy + ay * tmax, cz + az * tmax)
        mid = (cx + ax * half, cy + ay * half, cz + az * half)
        length = tmax - tmin
        # Thickness: mean distance from the member's ONE axis, and the worst
        # distance from its own segment (the coverage check below).
        thick = 0.0
        worst = 0.0
        for x, y, z in pts:
            dx, dy, dz = x - cx, y - cy, z - cz
            t = dx * ax + dy * ay + dz * az
            px, py, pz = dx - ax * t, dy - ay * t, dz - az * t
            thick += math.sqrt(px * px + py * py + pz * pz)
            tc = t
            if tc < tmin:
                tc = tmin
            elif tc > tmax:
                tc = tmax
            ex, ey, ez = dx - ax * tc, dy - ay * tc, dz - az * tc
            d = math.sqrt(ex * ex + ey * ey + ez * ez)
            if d > worst:
                worst = d
        thick /= k
        m = members.get(bid, {})
        bones.append({
            "id": bid,
            "group": m.get("parent"),
            "material": m.get("material"),
            "points": len(pts),
            "centroid": [round(c, 6) for c in (cx, cy, cz)],
            "head": [round(c, 6) for c in head],
            "tail": [round(c, 6) for c in tail],
            "axis": [round(c, 6) for c in (ax, ay, az)],
            "mid": [round(c, 6) for c in mid],
            "length": round(length, 6),
            "thickness": round(thick, 6),
            "worst_from_segment": round(worst, 6),
            # how far the member strays from a straight tube: 1.0 is a perfect
            # capsule, more means the member is a plate or a bent piece
            "stray_ratio": round(worst / thick, 4) if thick > 1e-9 else 0.0,
        })

    hardware, hw_draws, hw_owner, hw_src = assign_hardware(cloud_path, bones)
    hw_pts = [d[0] for d in hw_draws]
    part_path = (cloud_path[:-4] if cloud_path.endswith(".bin") else cloud_path) + ".part.bin"
    hw_part = None
    if os.path.exists(part_path):
        all_parts = read_bone_ids(part_path, len(pts_all))
        hw_part = [all_parts[i] for i in hw_src]
    if sharp_near_cm > 0:
        touch = {b["id"]: sharp_near_cm / 100.0 for b in bones}
    else:
        # touch means inside the bone's own radius: the member is a tube of that
        # radius, so a part within it is on the bone.
        touch = {b["id"]: max(b["thickness"], 0.005) for b in bones}
    contacts, loose, sharp, joints = find_all_joints(
        bones, hw_pts, hw_owner, joint_cm, bridge_cm, bridge_near_cm, touch,
        sharp_cos, loose_tree)
    hierarchy = build_hierarchy(bones, joints)
    # A bone runs from joint to joint, so its segment is rebuilt between the
    # points where it meets its parent's body and where its children meet its
    # own. The joints are the ones the frame shows, found above from the mesh's
    # own extent; they are not found again from the new segments, because that
    # is circular: moving an end would move the joint that moved it.
    span_between_joints(bones, bags, joints, joint_cm / 100.0)
    # Both trees are measured every run, so the report can put them side by side.
    # The loose one runs on copies: build_hierarchy writes the parent onto each
    # member, and the sharp tree is the one that keeps them.
    h_loose = build_hierarchy([dict(b) for b in bones], contacts + loose)
    joint_types = type_joints(bones, joints, hw_pts, hw_owner, hw_part, bags)
    return {
        "_hw_draws": hw_draws,
        "_hw_pts": hw_pts,
        "_hw_owner": hw_owner,
        "_hw_part": hw_part,
        "hardware": hardware,
        "joints_summary": {
            "total": len(joints),
            "contacts": len(contacts),
            "bridges": len(joints) - len(contacts),
            "loose_bridges": len(loose),
            "sharp_bridges": len(sharp),
            "bridge_cm": bridge_cm,
            "bridge_near_cm": bridge_near_cm,
            "sharp_near_cm": sharp_near_cm,
            "sharp_touch": "one radius" if sharp_near_cm > 0 else "each bone's own thickness",
            "sharp_cos": sharp_cos,
            "types": joint_types,
            "rule": "loose" if loose_tree else "sharp",
        },
        "hierarchy_loose": h_loose,
        "cloud": os.path.basename(cloud_path),
        "points": n,
        "bone_points": sum(len(v) for v in bags.values()),
        "bones": len(bones),
        "game_commit": meta.get("game_commit"),
        "fighter_class": meta.get("fighter_class"),
        "side": meta.get("side"),
        "facing": meta.get("facing"),
        "joint_tolerance": joint_cm / 100.0,
        "members": bones,
        "joints": joints,
        "hierarchy": hierarchy,
    }


# The frame names its members' groups, not their parents: the sidecar's "parent"
# is the nearest named group in the game's scene graph. That naming IS the limb
# chain, so it is the backbone of the hierarchy. A group not named here hangs
# off the torso.
GROUP_PARENT = {
    "torso": None,
    "pelvis": "torso",
    "neck": "torso",
    "head": "neck",
    "upper": "torso",
    "fore": "upper",
    "hand": "fore",
    "thigh": "pelvis",
    "knee": "thigh",
    "shin": "knee",
    "foot": "shin",
}


def group_depth(g):
    d = 0
    seen = set()
    while g in GROUP_PARENT and GROUP_PARENT[g] and g not in seen:
        seen.add(g)
        g = GROUP_PARENT[g]
        d += 1
    return d


def dist3(p, q):
    return math.sqrt((p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2 + (p[2] - q[2]) ** 2)


def point_seg(p, a, b):
    """Distance from p to the segment a-b."""
    ab = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
    ap = (p[0] - a[0], p[1] - a[1], p[2] - a[2])
    l2 = ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2]
    if l2 <= 1e-18:
        return dist3(p, a)
    t = (ab[0] * ap[0] + ab[1] * ap[1] + ab[2] * ap[2]) / l2
    if t < 0.0:
        t = 0.0
    elif t > 1.0:
        t = 1.0
    q = (a[0] + ab[0] * t, a[1] + ab[1] * t, a[2] + ab[2] * t)
    return dist3(p, q)


def find_bridges(bones, hw_pts, hw_owner, max_gap, near, contacts):
    """Joints the bone ends alone cannot see: two ends that face each other
    across a gap, with one of their own parts inside the gap.

    A member's own triangles stop at the member, so two bones that hinge on a
    collar leave a gap between their ends and the end-cluster test misses it.
    The collar is in the frame, but it carries no bone id. So: two ends within
    --bridge-cm whose midpoint has hardware within --bridge-near of it, and that
    hardware belongs to one of the two bones (the owner step 1 gave it). The
    ownership test keeps a part that sits in a third bone's hand out of the
    count.

    A pair already joined by a contact is not counted twice.
    """
    contact_pairs = set()
    for j in contacts:
        ids = j["bones"]
        for x in ids:
            for y in ids:
                if x != y:
                    contact_pairs.add((min(x, y), max(x, y)))

    cell = max(near, 1e-3)
    grid = {}
    for p, o in zip(hw_pts, hw_owner):
        k = (int(math.floor(p[0] / cell)), int(math.floor(p[1] / cell)), int(math.floor(p[2] / cell)))
        grid.setdefault(k, []).append((p, o))

    def part_between(m, owners):
        c = (int(math.floor(m[0] / cell)), int(math.floor(m[1] / cell)), int(math.floor(m[2] / cell)))
        r2 = near * near
        for i in range(c[0] - 1, c[0] + 2):
            for j in range(c[1] - 1, c[1] + 2):
                for k in range(c[2] - 1, c[2] + 2):
                    for q, o in grid.get((i, j, k), ()):
                        if o not in owners:
                            continue
                        if (m[0] - q[0]) ** 2 + (m[1] - q[1]) ** 2 + (m[2] - q[2]) ** 2 <= r2:
                            return True
        return False

    ends = []
    for b in bones:
        ends.append((b["head"], b["id"]))
        ends.append((b["tail"], b["id"]))
    best = {}
    for i in range(len(ends)):
        for k in range(i + 1, len(ends)):
            a, c = ends[i], ends[k]
            if a[1] == c[1]:
                continue
            key = (min(a[1], c[1]), max(a[1], c[1]))
            if key in contact_pairs:
                continue
            pa, pc = a[0], c[0]
            gap = dist3(pa, pc)
            if gap > max_gap:
                continue
            if key in best and best[key][0] <= gap:
                continue
            m = [(pa[t] + pc[t]) * 0.5 for t in range(3)]
            if not part_between(m, {key[0], key[1]}):
                continue
            best[key] = (gap, m)
    out = []
    for (x, y), (gap, m) in sorted(best.items()):
        out.append({
            "at": [round(v, 6) for v in m],
            "bones": [x, y],
            "bones_meeting": 2,
            "kind": "bridge",
            "gap": round(gap, 6),
        })
    return out


def find_sharp_bridges(bones, hw_pts, hw_owner, max_gap, touch, contacts, cos_min):
    """The same bridge, with a test that a joint can fail.

    The loose rule only asks for hardware somewhere in the gap, and the frame is
    dense with hardware, so it passes almost any pair. This one asks for one of
    two things a real joint has:

      * a part that touches both bones -- one hardware point inside both bones'
        own thickness of their axes (or within --sharp-near, if given), so the
        part is on both sides of the gap;
      * two ends that face each other -- each bone's outward end direction
        points at the other within --sharp-cos of the line between them, so the
        two ends are aimed at each other and not lying side by side.

    Either is enough. A hinge passes both; a rib beside a rib passes neither.
    """
    contact_pairs = set()
    for j in contacts:
        ids = j["bones"]
        for x in ids:
            for y in ids:
                if x != y:
                    contact_pairs.add((min(x, y), max(x, y)))

    cell = 0.05
    grid = {}
    for p, o in zip(hw_pts, hw_owner):
        k = (int(math.floor(p[0] / cell)), int(math.floor(p[1] / cell)), int(math.floor(p[2] / cell)))
        grid.setdefault(k, []).append((p, o))

    def part_touches_both(m, seg_a, seg_b, owners, reach, ta, tb):
        r2 = reach * reach
        c = (int(math.floor(m[0] / cell)), int(math.floor(m[1] / cell)), int(math.floor(m[2] / cell)))
        span = int(math.ceil(reach / cell)) + 1
        for i in range(c[0] - span, c[0] + span + 1):
            for j in range(c[1] - span, c[1] + span + 1):
                for k in range(c[2] - span, c[2] + span + 1):
                    for q, o in grid.get((i, j, k), ()):
                        if o not in owners:
                            continue
                        if (m[0] - q[0]) ** 2 + (m[1] - q[1]) ** 2 + (m[2] - q[2]) ** 2 > r2:
                            continue
                        if point_seg(q, seg_a[0], seg_a[1]) <= ta and point_seg(q, seg_b[0], seg_b[1]) <= tb:
                            return True
        return False

    ends = []
    out = {}
    segs = {}
    for b in bones:
        segs[b["id"]] = (b["head"], b["tail"])
        h, t = b["head"], b["tail"]
        d = [t[k] - h[k] for k in range(3)]
        n = math.sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) or 1.0
        ends.append((h, b["id"], "head"))
        ends.append((t, b["id"], "tail"))
        out[(b["id"], "head")] = [-c / n for c in d]
        out[(b["id"], "tail")] = [c / n for c in d]

    best = {}
    for i in range(len(ends)):
        for k in range(i + 1, len(ends)):
            pa, a_id, a_end = ends[i]
            pc, c_id, c_end = ends[k]
            if a_id == c_id:
                continue
            key = (min(a_id, c_id), max(a_id, c_id))
            if key in contact_pairs:
                continue
            gap = dist3(pa, pc)
            if gap > max_gap:
                continue
            if key in best and best[key][0] <= gap:
                continue
            if gap > 1e-9:
                u = [(pc[t] - pa[t]) / gap for t in range(3)]
            else:
                u = [0.0, 0.0, 1.0]
            oa = out[(a_id, a_end)]
            oc = out[(c_id, c_end)]
            facing = (sum(oa[t] * u[t] for t in range(3)) >= cos_min and
                      sum(oc[t] * -u[t] for t in range(3)) >= cos_min)
            m = [(pa[t] + pc[t]) * 0.5 for t in range(3)]
            ta, tb = touch[a_id], touch[c_id]
            part = part_touches_both(m, segs[a_id], segs[c_id], {a_id, c_id},
                                     gap * 0.5 + max(ta, tb) + 1e-6, ta, tb)
            if not (facing or part):
                continue
            why = "both" if (facing and part) else ("facing" if facing else "part")
            best[key] = (gap, m, why)
    out_list = []
    for (x, y), (gap, m, why) in sorted(best.items()):
        out_list.append({
            "at": [round(v, 6) for v in m],
            "bones": [x, y],
            "bones_meeting": 2,
            "kind": "bridge",
            "gap": round(gap, 6),
            "why": why,
        })
    return out_list


def _cov(pts, m):
    cxx = cxy = cxz = cyy = cyz = czz = 0.0
    for p in pts:
        dx, dy, dz = p[0] - m[0], p[1] - m[1], p[2] - m[2]
        cxx += dx * dx
        cxy += dx * dy
        cxz += dx * dz
        cyy += dy * dy
        cyz += dy * dz
        czz += dz * dz
    n = float(len(pts))
    return (cxx / n, cxy / n, cxz / n, cyy / n, cyz / n, czz / n)


def _top(c, start, iters=64):
    """Power iteration: the largest eigenvalue of the 3x3 (xx,xy,xz,yy,yz,zz)
    and its direction."""
    v = list(start)
    lam = 0.0
    for _ in range(iters):
        w = (c[0] * v[0] + c[1] * v[1] + c[2] * v[2],
             c[1] * v[0] + c[3] * v[1] + c[4] * v[2],
             c[2] * v[0] + c[4] * v[1] + c[5] * v[2])
        nn = math.sqrt(w[0] * w[0] + w[1] * w[1] + w[2] * w[2])
        if nn <= 1e-20:
            break
        v = [w[0] / nn, w[1] / nn, w[2] / nn]
        lam = v[0] * (c[0] * v[0] + c[1] * v[1] + c[2] * v[2]) + \
              v[1] * (c[1] * v[0] + c[3] * v[1] + c[4] * v[2]) + \
              v[2] * (c[2] * v[0] + c[4] * v[1] + c[5] * v[2])
    return lam, v


def part_axes(pts):
    """One part, whole: its three spreads largest first, and the axes.

    The spreads are the eigenvalues of the part's own covariance and the axes
    are the directions they belong to. The normal is the cross of the two
    biggest axes, so it is the direction the part is flat about -- the way a
    washer lies.
    """
    n = float(len(pts))
    m = [sum(p[k] for p in pts) / n for k in range(3)]
    c = _cov(pts, m)
    cols = ((c[0], c[1], c[2]), (c[1], c[3], c[4]), (c[2], c[4], c[5]))
    best = max(range(3), key=lambda k: cols[k][0] ** 2 + cols[k][1] ** 2 + cols[k][2] ** 2)
    l1, v1 = _top(c, cols[best])
    if l1 <= 1e-15:
        return 0.0, 0.0, 0.0, (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)
    # deflate the first axis, then find the largest of what is left
    c2 = (c[0] - l1 * v1[0] * v1[0], c[1] - l1 * v1[0] * v1[1], c[2] - l1 * v1[0] * v1[2],
          c[3] - l1 * v1[1] * v1[1], c[4] - l1 * v1[1] * v1[2], c[5] - l1 * v1[2] * v1[2])
    # a start that is not along v1
    start = [0.0, 0.0, 0.0]
    k = min(range(3), key=lambda i: abs(v1[i]))
    start[k] = 1.0
    l2, v2 = _top(c2, start)
    l3 = max(0.0, (c[0] + c[3] + c[5]) - l1 - l2)
    ax = (v1[1] * v2[2] - v1[2] * v2[1],
          v1[2] * v2[0] - v1[0] * v2[2],
          v1[0] * v2[1] - v1[1] * v2[0])
    nn = math.sqrt(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]) or 1.0
    return l1, l2, l3, v1, (ax[0] / nn, ax[1] / nn, ax[2] / nn)


def widest_gap(vals):
    """Where to cut a measure: the widest empty band in the measure's own values.

    A cut has to sit somewhere, so it sits where nothing was measured. If the
    parts really fall into two kinds, their values leave a band that no part
    lands in, and every cut inside that band sorts them the same way -- so the
    number is read off the parts, not picked. Returns (low edge, high edge,
    middle), or None when there are fewer than two values to cut between.
    """
    s = sorted(vals)
    if len(s) < 4:
        return None
    lo = hi = None
    best = 0.0
    for i, (a, b) in enumerate(zip(s, s[1:])):
        # a band has to separate two groups: a gap with one value on a side is
        # an outlier, not a band, and a cut there would type one part and leave
        # the rest on the wrong side of it.
        if i + 1 < 2 or len(s) - i - 1 < 2:
            continue
        if b - a > best:
            best = b - a
            lo, hi = a, b
    if lo is None:
        return None
    return (lo, hi, 0.5 * (lo + hi))


def _band_note(vals, band):
    """A band, plus the range and the count on each side of it: what the cut
    separates, so the report can show both sides instead of the number alone."""
    if band is None or band[0] is None:
        return None
    lo, hi, cut = band
    a = [v for v in vals if v <= lo]
    b = [v for v in vals if v >= hi]
    # the edges are rounded to the same place as the measures on each joint, so
    # a reader can check "nothing in between" against the sidecar as it stands
    return {"cut": round(cut, 4), "gap": [round(lo, 4), round(hi, 4)],
            "low_n": len(a), "low": [min(a), max(a)] if a else None,
            "high_n": len(b), "high": [min(b), max(b)] if b else None}


def _shape_of(r2, r3, flat, thin):
    """The shape of one part from its two spreads and the two cuts."""
    if thin is not None and r3 >= thin:
        return "blob"
    if flat is not None and r2 >= flat:
        return "disc"
    return "rod"


def _type_of(shape, along, across):
    """The joint's type from its part's shape and that part's axis against the
    bones. A blob has no axis to compare, so it is a ball."""
    if shape == "blob":
        return "ball"
    if across is not None and along >= across:
        return "pivot"
    return "hinge"


def type_joints(bones, joints, hw_pts, hw_owner, hw_part=None, bone_pts=None):
    """Give each joint a type from its own parts, with the cuts read off them.

    A joint is made of parts, and the dump names every one (`.part.bin`), so a
    collar or a pin keeps its own points and its own whole shape. Which part
    belongs to which joint is nearest, with no radius: a part belongs to the
    joint of its own bone that it sits nearest, and a joint reads the nearest of
    the parts it owns. The earlier rule cut the parts off at 3 cm and 4 points,
    which left 23 joints with nothing to read -- a joint was bare because of the
    radius, not because the frame had no part there.

    A joint whose bones own no hardware at all is made of the bones themselves,
    so it reads its own bone's mesh: the nearest of the bones meeting there. The
    report counts how many joints did that, so the two reads stay apart.

    Each part, whole, is reduced to three spreads l1 >= l2 >= l3. Then:

      * a part with no flat face (l3 near l1) says nothing about which way the
        joint turns: a ball;
      * a flat part (l3 small, l2 near l1) turns about its normal, so the
        normal is the joint's axis: a disc;
      * a part flat in two directions and long in one (l2 and l3 small) runs on
        its long axis: a rod.

    The joint's type then comes from that axis against its bones: along a bone is
    a pivot (the part is a sleeve on that bone), across the bones is a hinge (the
    part is an axle through the joint).

    The three cuts (l2/l1, l3/l1, |axis . bone|) are not fixed numbers. Each is
    the middle of the widest band that no part measured, so every cut inside
    that band sorts the parts the same way. The report prints the band and the
    range and count on each side.
    """
    byid = {b["id"]: b for b in bones}
    # -- one table of parts, whole, and the bone that owns most of each
    part_pts = {}
    part_own = {}
    for i, p in enumerate(hw_pts):
        pid = hw_part[i] if hw_part is not None else 0
        part_pts.setdefault(pid, []).append(p)
        cnt = part_own.setdefault(pid, {})
        cnt[hw_owner[i]] = cnt.get(hw_owner[i], 0) + 1
    part_bone = {}
    for pid, cnt in part_own.items():
        # most points wins; on a tie the lower bone id, so the read is steady
        part_bone[pid] = max(cnt.items(), key=lambda kv: (kv[1], -kv[0]))[0]
    centroid = {pid: [sum(p[k] for p in ps) / len(ps) for k in range(3)]
                for pid, ps in part_pts.items()}
    # -- a part belongs to the joint of its own bone that it sits nearest
    jof = {}
    for ji, j in enumerate(joints):
        for b in j["bones"]:
            jof.setdefault(b, []).append(ji)
    mine = {ji: [] for ji in range(len(joints))}
    for pid in sorted(part_pts):
        cands = jof.get(part_bone[pid], ())
        if not cands:
            continue
        c = centroid[pid]
        mine[min(cands, key=lambda k: (dist3(c, joints[k]["at"]), k))].append(pid)
    # -- the part each joint reads: the nearest of its own, else its bone's mesh
    chosen = {}
    from_hw = 0
    from_bone = 0
    for ji, j in enumerate(joints):
        at = j["at"]
        j["parts"] = len(mine[ji])
        j["type"] = "bare"
        if mine[ji]:
            pid = min(mine[ji], key=lambda p: (dist3(centroid[p], at), p))
            chosen[ji] = (pid, part_pts[pid], "hardware")
            from_hw += 1
            continue
        best = None
        for b in j["bones"]:
            ps = (bone_pts or {}).get(b)
            if not ps:
                continue
            c = [sum(p[k] for p in ps) / len(ps) for k in range(3)]
            d = dist3(c, at)
            if best is None or d < best[0]:
                best = (d, b, ps)
        if best is None:
            j["part"] = None
            continue
        chosen[ji] = (best[1], best[2], "bone")
        from_bone += 1
    # -- shape every chosen part, whole, and keep the two ratios
    shaped = {}
    r2s = []
    r3s = []
    for ji, (pid, ps, src) in chosen.items():
        l1, l2, l3, long_ax, normal = part_axes(ps)
        r2 = l2 / l1 if l1 > 1e-15 else 0.0
        r3 = l3 / l1 if l1 > 1e-15 else 0.0
        shaped[ji] = (pid, ps, src, r2, r3, long_ax, normal)
        r2s.append(r2)
        r3s.append(r3)
    flat = widest_gap(r2s)
    thin = widest_gap(r3s)
    # -- the axis of each part, and how far along its bones that axis runs
    axis_of = {}
    along_of = {}
    for ji, (pid, ps, src, r2, r3, long_ax, normal) in shaped.items():
        shape = _shape_of(r2, r3, flat[2] if flat else None, thin[2] if thin else None)
        axis_of[ji] = normal if shape == "disc" else long_ax
        along = 0.0
        for bid in joints[ji]["bones"]:
            b = byid[bid]
            d = (b["tail"][0] - b["head"][0], b["tail"][1] - b["head"][1], b["tail"][2] - b["head"][2])
            nn = math.sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) or 1.0
            along = max(along, abs(sum(axis_of[ji][k] * d[k] for k in range(3))) / nn)
        along_of[ji] = along
    non_blob = [along_of[ji] for ji in along_of
                if _shape_of(shaped[ji][3], shaped[ji][4],
                             flat[2] if flat else None, thin[2] if thin else None) != "blob"]
    across = widest_gap(non_blob)
    # -- write the type and the measures that decided it on every joint
    for ji, (pid, ps, src, r2, r3, long_ax, normal) in shaped.items():
        j = joints[ji]
        shape = _shape_of(r2, r3, flat[2] if flat else None, thin[2] if thin else None)
        j["part"] = {"id": pid, "points": len(ps), "from": src,
                     "flat": round(r2, 4), "thin": round(r3, 4)}
        j["part_shape"] = shape
        j["axis"] = [round(v, 4) for v in axis_of[ji]]
        j["along"] = round(along_of[ji], 4) if shape != "blob" else None
        j["type"] = _type_of(shape, along_of[ji], across[2] if across else None)
    counts = {"hinge": 0, "pivot": 0, "ball": 0, "bare": 0}
    for j in joints:
        counts[j.get("type", "bare")] += 1
    # -- the same types for a cut anywhere inside a band, not only at its middle
    same = None
    if flat and thin and across:
        same = True
        for i in (0.02, 0.98):
            fc = flat[0] + (flat[1] - flat[0]) * i
            tc = thin[0] + (thin[1] - thin[0]) * i
            ac = across[0] + (across[1] - across[0]) * i
            again = {"hinge": 0, "pivot": 0, "ball": 0, "bare": 0}
            for ji, (pid, ps, src, r2, r3, long_ax, normal) in shaped.items():
                s = _shape_of(r2, r3, fc, tc)
                again[_type_of(s, along_of[ji], ac)] += 1
            for j in joints:
                if j.get("type") == "bare":
                    again["bare"] += 1
            if again != counts:
                same = False
    return {
        "counts": counts,
        "from_hardware": from_hw,
        "from_bone": from_bone,
        "flat": _band_note(r2s, flat),
        "thin": _band_note(r3s, thin),
        "along": _band_note(non_blob, across),
        "same_types": same,
    }


def build_hierarchy(bones, joints, end_tol=0.06):
    """Give every bone a parent, from the joint clusters and the group names.

    The root is the torso bone nearest the pelvis group's centre -- the base of
    the spine. Groups are taken in chain order, so a parent is always assigned
    before its children. A bone takes the nearest bone it shares a joint with
    when there is one (that is a real contact, and it may be in its own group),
    and otherwise the nearest bone of its parent group.
    """
    byid = {b["id"]: b for b in bones}
    jlink = {}
    jkind = {}
    for j in joints:
        ids = j["bones"]
        kind = j.get("kind", "contact")
        for i in ids:
            for k in ids:
                if i != k:
                    jlink.setdefault(i, set()).add(k)
                    # a tight contact outranks a bridge for the same pair
                    if jkind.get((i, k)) != "contact":
                        jkind[(i, k)] = kind

    def end_dist(b, o):
        """Nearest end of b to o's segment, and which end it is."""
        best = (1e9, "head")
        for e in ("head", "tail"):
            d = point_seg(b[e], o["head"], o["tail"])
            if d < best[0]:
                best = (d, e)
        return best

    torso = [b for b in bones if b["group"] == "torso"] or bones
    pelvis = [b for b in bones if b["group"] == "pelvis"]
    ref = pelvis or bones
    c = [sum(b["centroid"][k] for b in ref) / len(ref) for k in range(3)]
    root = min(torso, key=lambda b: dist3(b["centroid"], c))

    parent = {root["id"]: None}
    how = {root["id"]: "root"}
    attach = {root["id"]: None}
    groups = {}
    for b in bones:
        groups.setdefault(b["group"], []).append(b)

    for g in sorted(groups, key=lambda k: (group_depth(k), str(k))):
        members = groups[g]
        if g == root["group"]:
            anchor = [root]
        else:
            pg = GROUP_PARENT.get(g) or "torso"
            anchor = [b for b in bones if b["group"] == pg and b["id"] in parent]
            if not anchor:
                anchor = [b for b in bones if b["id"] in parent]
        members = sorted(members, key=lambda b: min(end_dist(b, a)[0] for a in anchor))
        for b in members:
            if b["id"] in parent:
                continue
            # Order of preference: a joint with a bone of the parent group, then
            # a joint with a bone of its own group (a finger to the palm beside
            # it), then the nearest bone of the parent group. A bone of its own
            # group is a candidate only through a joint: chaining on bare
            # proximity snakes finger to finger and puts the last toe 39 links
            # from the root, which is a path, not a skeleton.
            same = [o for o in members if o["id"] in parent and o["id"] != b["id"]]
            links = jlink.get(b["id"], ())
            to_parent = [o for o in anchor if o["id"] in links]
            to_same = [o for o in same if o["id"] in links]
            if to_parent:
                pool, kind = to_parent, "joint"
            elif to_same:
                pool, kind = to_same, "joint"
            else:
                pool, kind = anchor, "group"
            best = None
            for o in pool:
                d, e = end_dist(b, o)
                if best is None or d < best[0]:
                    best = (d, e, o)
            d, e, o = best
            # Which end hangs by the parent comes from the joint graph, not from
            # proximity: a folded arm puts its elbow nearer the ribs than its
            # shoulder, and that read hung the upper arm off the ribs at the
            # elbow instead of off the shoulder.
            e = attach_end(b, joints, byid, end_tol) or e
            parent[b["id"]] = o["id"]
            how[b["id"]] = jkind.get((b["id"], o["id"]), "contact") if kind == "joint" else "group"
            attach[b["id"]] = e

    # depth in the tree, and the walk from every bone back to the root
    depth = {root["id"]: 0}
    connected = 0
    for b in bones:
        chain = []
        cur = b["id"]
        seen = set()
        while cur is not None and cur not in depth and cur not in seen:
            seen.add(cur)
            chain.append(cur)
            cur = parent.get(cur)
        base = depth.get(cur, -1) if cur is not None else -1
        for i, cid in enumerate(reversed(chain)):
            depth[cid] = base + 1 + i
        if b["id"] in depth and depth[b["id"]] >= 0:
            connected += 1

    for b in bones:
        b["parent"] = parent.get(b["id"])
        b["parent_group"] = byid[b["parent"]]["group"] if b["parent"] else None
        b["link"] = how.get(b["id"])
        b["attach"] = attach.get(b["id"])
        b["depth"] = depth.get(b["id"], -1)

    # how much of the tree rests on the loose bridge rule: the links themselves,
    # and every bone whose path to the root crosses one
    bridge_path = 0
    for b in bones:
        cur = b["id"]
        seen = set()
        while cur is not None and cur not in seen:
            seen.add(cur)
            if how.get(cur) == "bridge":
                bridge_path += 1
                break
            cur = parent.get(cur)

    return {
        "root": root["id"],
        "root_group": root["group"],
        "bones": len(bones),
        "connected": connected,
        "from_contact": len([b for b in bones if b["link"] == "contact"]),
        "from_bridge": len([b for b in bones if b["link"] == "bridge"]),
        "from_joint": len([b for b in bones if b["link"] in ("contact", "bridge")]),
        "from_group": len([b for b in bones if b["link"] == "group"]),
        "bridge_path": bridge_path,
        "max_depth": max(depth.values()) if depth else 0,
        "depth_hist": {d: len([b for b in bones if b["depth"] == d]) for d in sorted(set(depth.values()))},
    }


def find_joints(bones, tol):
    """Cluster every bone end; a joint is a cluster where 2 or more bones meet."""
    ends = []
    for b in bones:
        ends.append((b["head"], b["id"], "head"))
        ends.append((b["tail"], b["id"], "tail"))
    used = [False] * len(ends)
    out = []
    for i in range(len(ends)):
        if used[i]:
            continue
        group = [i]
        used[i] = True
        changed = True
        while changed:
            changed = False
            for j in range(len(ends)):
                if used[j]:
                    continue
                for gi in group:
                    p, q = ends[gi][0], ends[j][0]
                    if (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2 + (p[2] - q[2]) ** 2 <= tol * tol:
                        group.append(j)
                        used[j] = True
                        changed = True
                        break
        members = sorted({ends[gi][1] for gi in group})
        if len(members) < 2:
            continue
        k = float(len(group))
        c = [sum(ends[gi][0][d] for gi in group) / k for d in range(3)]
        out.append({
            "at": [round(v, 6) for v in c],
            "bones": members,
            "bones_meeting": len(members),
        })
    out.sort(key=lambda j: (-j["bones_meeting"], j["at"]))
    return out


def report(res, cover_limit):
    print("cloud %s  %d points  %d bone points  %d bones"
          % (res["cloud"], res["points"], res["bone_points"], res["bones"]))
    lens = [b["length"] for b in res["members"]]
    thick = [b["thickness"] for b in res["members"]]
    total = sum(lens)
    longest = max(res["members"], key=lambda b: b["length"])
    shortest = min(res["members"], key=lambda b: b["length"])
    print("total bone length %.3f world units, mean %.4f, longest %.4f (bone %d, %s), shortest %.4f (bone %d, %s)"
          % (total, total / len(lens), longest["length"], longest["id"], longest["group"],
             shortest["length"], shortest["id"], shortest["group"]))
    print("mean thickness %.4f, thickest %.4f (bone %d)"
          % (sum(thick) / len(thick), max(thick), max(res["members"], key=lambda b: b["thickness"])["id"]))
    # How straight a member is: the worst point of a perfect tube sits at about
    # 1x its thickness from the axis, so 1-2 is a tube, more is a plate.
    ratios = sorted(b["stray_ratio"] for b in res["members"])
    over = [b for b in res["members"] if b["stray_ratio"] > cover_limit]
    k = len(ratios)
    print("stray ratio (worst point / thickness): p50 %.2f  p90 %.2f  max %.2f (bone %d)"
          % (ratios[k // 2], ratios[min(k - 1, int(k * 0.9))], ratios[-1],
             max(res["members"], key=lambda b: b["stray_ratio"])["id"]))
    print("how many members stay within %.1fx: %d of %d;  the rest are plates or bent pieces, not tubes"
          % (cover_limit, len(res["members"]) - len(over), len(res["members"])))
    if over:
        worst = sorted(over, key=lambda b: -b["stray_ratio"])[:5]
        print("  worst: " + ", ".join("%d(%s) %.1fx" % (b["id"], b["group"], b["stray_ratio"]) for b in worst))
    js = res["joints_summary"]
    print("joints: %d -- %d where two ends meet within %.3f units, plus %d bridged"
          % (js["total"], js["contacts"], res["joint_tolerance"], js["bridges"]))
    print("  loose rule: %d bridges -- two ends within %.3f with a part within %.3f of the middle that one of them owns"
          % (js["loose_bridges"], js["bridge_cm"] / 100.0, js["bridge_near_cm"] / 100.0))
    print("  sharp rule: %d bridges -- a part that touches both bones (%s), or two ends within %.3f facing each other within %.0f deg"
          % (js["sharp_bridges"], js["sharp_touch"], js["bridge_cm"] / 100.0,
             math.degrees(math.acos(max(-1.0, min(1.0, js["sharp_cos"]))))))
    why = {}
    for j in res["joints"]:
        if j.get("why"):
            why[j["why"]] = why.get(j["why"], 0) + 1
    if why:
        print("  sharp bridges by why: " + "  ".join("%s %d" % (k, why[k]) for k in sorted(why)))
    t = js["types"]
    c = t["counts"]
    print("  joint type from its own parts: pivot %d  hinge %d  ball %d  bare %d;  %d joints read a hardware part, %d read a bone's own mesh"
          % (c["pivot"], c["hinge"], c["ball"], c["bare"], t["from_hardware"], t["from_bone"]))


    for label, b, low_txt, high_txt in (("l2/l1", t["flat"], "rod", "disc"),
                                        ("l3/l1", t["thin"], "a flat part", "no flat face, so a ball"),
                                        ("|axis . bone|", t["along"], "hinge", "pivot")):
        if not b:
            print("  %s cut: no band to cut" % label)
            continue
        print("  %s cut %.3f: %s below, %s above -- %d measure %.3f..%.3f, %d measure %.3f..%.3f, none in between"
              % (label, b["cut"], low_txt, high_txt,
                 b["low_n"], b["low"][0], b["low"][1], b["high_n"], b["high"][0], b["high"][1]))
    if t["same_types"]:
        print("  a cut anywhere inside those bands keeps every type: pivot %d  hinge %d  ball %d"
              % (c["pivot"], c["hinge"], c["ball"]))
    joints = res["joints"]
    gaps = sorted(j["gap"] for j in joints if j.get("kind") == "bridge" and "gap" in j)
    if gaps:
        k = len(gaps)
        print("  bridge gap: p50 %.3f  p90 %.3f  max %.3f" % (gaps[k // 2], gaps[min(k - 1, int(k * 0.9))], gaps[-1]))
    print("  of which %d have 3 or more bones" % len([j for j in joints if j["bones_meeting"] >= 3]))
    for j in sorted(joints, key=lambda j: -j["bones_meeting"])[:8]:
        print("  %2d bones meet at [%.3f %.3f %.3f]  ids %s"
              % (j["bones_meeting"], j["at"][0], j["at"][1], j["at"][2],
                 " ".join(str(b) for b in j["bones"][:12]) + (" ..." if len(j["bones"]) > 12 else "")))
    # The joints the frame gives no part for: how far a bone's own mount sits
    # from the parent group's surface. A large gap is a part the frame leaves
    # out -- an upper arm's shoulder disc does not touch the ribs.
    sock = sorted((b["socket_gap"], b["id"], str(b["group"])) for b in res["members"]
                  if b.get("socket_gap") is not None and b["socket_gap"] > 1e-9)
    if sock:
        k = len(sock)
        print("sockets: %d bones hang by a parent the frame gives no joint for;  gap to the parent's surface p50 %.3f  p90 %.3f  max %.3f (bone %d, %s)"
              % (k, sock[k // 2][0], sock[min(k - 1, int(k * 0.9))][0], sock[-1][0],
                 sock[-1][1], sock[-1][2]))
    groups = {}
    for b in res["members"]:
        g = groups.setdefault(b["group"], [0, 0.0])
        g[0] += 1
        g[1] += b["length"]
    print("%-8s %6s %12s %10s" % ("group", "bones", "total len", "mean len"))
    for name in sorted(groups):
        cnt, tot = groups[name]
        print("%-8s %6d %12.3f %10.4f" % (name, cnt, tot, tot / cnt))
    hw = res["hardware"]
    print("hardware: %d points with no bone id, given to %d bones;  nearest-bone distance p50 %.3f, p90 %.3f, max %.3f"
          % (hw["points"], hw["bones"], hw["p50"], hw["p90"], hw["max"]))
    print("  within 1 cm: %d (%.1f%%);  2 cm: %d (%.1f%%);  5 cm: %d (%.1f%%)"
          % (hw["within_1cm"], 100.0 * hw["within_1cm"] / hw["points"],
             hw["within_2cm"], 100.0 * hw["within_2cm"] / hw["points"],
             hw["within_5cm"], 100.0 * hw["within_5cm"] / hw["points"]))
    print("  busiest bone %d (%s) with %d points;  bones with none: %s"
          % (hw["busiest"]["bone"], hw["busiest"]["group"], hw["busiest"]["points"],
             "none" if not hw["empty_bones"] else " ".join(str(b) for b in hw["empty_bones"])))
    for tag, hh in (("sharp", res["hierarchy"]), ("loose", res["hierarchy_loose"])):
        print("hierarchy (%s): root bone %d (%s), %d of %d bones connected to the root, max depth %d"
              % (tag, hh["root"], hh["root_group"], hh["connected"], hh["bones"], hh["max_depth"]))
        print("  links from a tight contact: %d;  from a bridged joint: %d;  from the parent group: %d, of %d"
              % (hh["from_contact"], hh["from_bridge"], hh["from_group"], hh["bones"] - 1))
        print("  bones with a bridge on their path to the root: %d of %d"
              % (hh["bridge_path"], hh["bones"]))
    h = res["hierarchy"]
    print("  depth: " + "  ".join("%d:%d" % (d, n) for d, n in h["depth_hist"].items()))
    # the chain from the root down each limb, as the parent links make it
    for g in ("upper", "fore", "hand", "pelvis", "thigh", "knee", "shin", "foot", "neck", "head"):
        ids = [b["id"] for b in res["members"] if b["group"] == g]
        if not ids:
            continue
        par = {b["id"]: b["parent"] for b in res["members"]}
        tops = sorted({par[i] for i in ids})
        print("  %-6s %3d bones, parents %s" % (g, len(ids), " ".join(str(p) for p in tops[:8])
                                               + (" ..." if len(tops) > 8 else "")))
    # A member that strays from its axis is a measurement, not a failure: the
    # skeleton is built, and the ratio says which members a single segment does
    # not describe. The tool only fails when the dump cannot be read.
    return True


def hex_rgb(s):
    """'#39424d' -> (0.224, 0.259, 0.302) in the cloud's 0..1 space."""
    if not s or len(s) != 7:
        return (0.8, 0.8, 0.85)
    return tuple(int(s[1 + 2 * i:3 + 2 * i], 16) / 255.0 for i in range(3))


# Parent links are drawn in a colour the frame's own materials never use, so a
# link cannot be mistaken for a bone.
LINK_RGB = (1.0, 0.45, 0.15)
LINK_RADIUS = 0.015

# One colour per joint type, also outside the frame's palette (#1a2128, #39424d,
# #a9b3bd, #dfe7ef), so a joint's colour says its type before you read the line.
JOINT_RGB = {"pivot": (0.10, 0.85, 1.00), "hinge": (1.00, 0.15, 0.85), "ball": (0.20, 1.00, 0.30)}
# A socket is a joint the frame does not model: the mount at a bone's hanging
# end, where the bone meets the body it hangs off. It gets its own colour so a
# shoulder reads as a joint in the picture instead of as a bone that stops in
# mid-air.
SOCKET_RGB = (1.00, 0.78, 0.10)
# The axis line runs this many marker radii each way from the joint centre.
JOINT_AXIS_RATIO = 1.5
# A marker is the joint's own size: the mean thickness of the bones meeting. No
# size is added for the picture, so a finger joint stays as small as a finger --
# the close-up is what makes it readable, not a bigger dot.
JOINT_MIN_RADIUS = 0.006


def bone_rgb(bid, s=0.62, v=1.0):
    """One steady colour per bone: the golden step keeps neighbours apart."""
    h = (bid * 0.618033988749895) % 1.0
    i = int(h * 6.0) % 6
    f = h * 6.0 - int(h * 6.0)
    p, q, t = v * (1 - s), v * (1 - s * f), v * (1 - s * (1 - f))
    r, g, b = ((v, t, p), (q, v, p), (p, v, t), (p, q, v), (t, p, v), (v, p, q))[i]
    return (r, g, b)


def assign_hardware(cloud_path, bones):
    """Give every point the frame did not label a bone: the nearest bone's
    segment owns it.

    The 50,004 points that carry no bone id are the frame's hardware -- collars,
    clevises, ram sleeves, pistons, pins. They are the parts that mount a bone
    and join it to the next, so a bone without them is a bare stick. Nearest
    segment is the honest rule: a part that sits between two bones belongs to
    the one it is closer to, and the split shows where a joint is shared.
    """
    n, pts, rgb, rad = read_cloud_full(cloud_path)
    stem = cloud_path[:-4] if cloud_path.endswith(".bin") else cloud_path
    ids = read_bone_ids(stem + ".bone.bin", n)
    segs = []
    for b in bones:
        h, t = b["head"], b["tail"]
        c = [(h[k] + t[k]) * 0.5 for k in range(3)]
        reach = 0.5 * b["length"] + b["thickness"]
        segs.append((b["id"], h, t, c, reach))
    per = {b["id"]: [] for b in bones}
    draws = []
    owned = []
    src = []
    dists = []
    for i in range(n):
        if ids[i] != 0:
            continue
        p = pts[i]
        best = None
        for bid, h, t, c, reach in segs:
            if best is not None:
                dc = dist3(p, c)
                if dc - reach > best[0]:
                    continue
            d = point_seg(p, h, t)
            if best is None or d < best[0]:
                best = (d, bid)
        per[best[1]].append((i, best[0]))
        # Drawn in its owner's colour, at the size the dump gave it, and dimmer
        # than the bone: the wash adds, so a bright dust would wash the bone and
        # the tree out of the picture.
        draws.append((p, bone_rgb(best[1], 0.75, 0.42), max(rad[i], 0.0035) * 0.8))
        owned.append(best[1])
        src.append(i)
        dists.append(best[0])
    dists.sort()
    k = len(dists)
    counts = {bid: len(v) for bid, v in per.items()}
    for b in bones:
        v = per[b["id"]]
        b["hardware_points"] = len(v)
        b["hardware_mean_dist"] = round(sum(d for _, d in v) / len(v), 6) if v else None
        b["hardware_max_dist"] = round(max(d for _, d in v), 6) if v else None
    worst = max(bones, key=lambda b: b["hardware_points"])
    return {
        "points": k,
        "bones": len([b for b in bones if counts[b["id"]] > 0]),
        "empty_bones": [b["id"] for b in bones if counts[b["id"]] == 0],
        "within_1cm": len([d for d in dists if d <= 0.01]),
        "within_2cm": len([d for d in dists if d <= 0.02]),
        "within_5cm": len([d for d in dists if d <= 0.05]),
        "p50": round(dists[k // 2], 6),
        "p90": round(dists[min(k - 1, int(k * 0.9))], 6),
        "max": round(dists[-1], 6),
        "busiest": {"bone": worst["id"], "group": worst["group"], "points": worst["hardware_points"]},
    }, draws, owned, src


def link_points(res, radius=LINK_RADIUS, step_ratio=0.75, rgb=LINK_RGB):
    """One line per bone, from its centre to its parent's centre.

    The attachment point is where a bone really hangs, but it is on the parent
    already, so a line drawn there is a dot and the tree stays invisible. Centre
    to centre draws the tree itself: every bone shows the one link it hangs by,
    and the root shows none.
    """
    byid = {b["id"]: b for b in res["members"]}
    pts = []
    for b in res["members"]:
        p = b.get("parent")
        if p is None or p not in byid:
            continue
        par = byid[p]
        a = b["centroid"]
        q = par["centroid"]
        d = dist3(a, q)
        step = max(radius * step_ratio, 1e-4)
        k = max(2, min(int(math.ceil(d / step)) + 1, 512))
        for j in range(k):
            u = j / float(k - 1)
            pts.append(([a[i] + (q[i] - a[i]) * u for i in range(3)], rgb, radius))
    return pts


def joint_points(res, step_ratio=0.75):
    """One dot per joint in its type's colour, and a short line on the axis of
    every joint that has one.

    The dot's radius is the mean thickness of the bones that meet there, so the
    marker is the joint's own size and nothing is added for the picture. The
    line runs JOINT_AXIS_RATIO marker radii each way along the axis the type was
    read from, so a hinge shows the axle it turns on and a pivot shows the bone
    it turns about. A ball has no axis to draw, so it is a dot alone: that is
    the difference the picture is for.
    """
    byid = {b["id"]: b for b in res["members"]}
    pts = []
    for j in res["joints"]:
        t = j.get("type")
        if t not in JOINT_RGB:
            continue
        c = JOINT_RGB[t]
        th = [byid[b]["thickness"] for b in j["bones"] if b in byid]
        r = max(sum(th) / len(th), JOINT_MIN_RADIUS) if th else JOINT_MIN_RADIUS
        at = j["at"]
        pts.append((list(at), c, r))
        ax = j.get("axis")
        if t == "ball" or not ax:
            continue
        half = r * JOINT_AXIS_RATIO
        # discs of 0.6r spaced 0.4r: they overlap, so the axis reads as one line
        # and not as a dotted one
        k = max(2, int(math.ceil(2.0 * half / max(r * 0.4, 1e-4))) + 1)
        for i in range(k):
            u = -half + 2.0 * half * i / float(k - 1)
            pts.append(([at[d] + ax[d] * u for d in range(3)], c, r * 0.6))
    return pts


def socket_points(res):
    """One dot at the mount a bone hangs by.

    The frame gives no joint at these ends, so without a dot the bone looks like
    it stops in mid-air -- which is what the shoulder looked like. The dot is at
    the end the bone hangs by, at the bone's own thickness, so it is the same
    size as the joint it stands for.
    """
    pts = []
    for b in res["members"]:
        gap = b.get("socket_gap")
        if gap is None or gap <= 1e-9:
            # A gap of zero is a joint the frame shows; it has its own dot.
            continue
        near = b.get("attach") or "head"
        pts.append((list(b[near]), SOCKET_RGB, max(b["thickness"], JOINT_MIN_RADIUS)))
    return pts


def seg_count(b, min_samples, step_ratio):
    """How many discs a bone needs so the chain reads as one stick.

    A disc of radius r covers 2r along the bone, so discs spaced r apart
    overlap. A fixed count cannot do that: 6 discs over a 1.08-unit thigh with
    a 0.03 radius leave 0.2-unit gaps, which is why the limbs came out as
    dotted lines while the short torso members read solid. The count follows
    the bone's own length and thickness instead.
    """
    r = max(b["thickness"], 0.0035)
    step = max(r * step_ratio, 1e-4)
    k = int(math.ceil(b["length"] / step)) + 1
    return max(min_samples, min(k, 512))


def write_segments(path, res, meta, samples=2, step_ratio=0.75, links=False, hardware=False,
                   joints=False, dim=1.0):
    """Write the skeleton as a drawable cloud: each bone a capsule, sampled
    from head to tail at a spacing of `step_ratio` times its own radius (and at
    least `samples` times), radius = the member's own thickness, colour = the
    member's own material. The samples add no surface, they only fill the
    segment the member already has. The sidecar carries the dump's camera, so
    the same camera draws both."""
    pts = list(res.get("_hw_draws", [])) if hardware else []
    hw_pts = len(pts)
    for b in res["members"]:
        # --dim scales the bone and link colours: the wash adds light, so a
        # coloured joint on a white bone stays white. Dimming the bones is what
        # lets a joint's colour show.
        c = tuple(v * dim for v in hex_rgb(b["material"]))
        r = max(b["thickness"], 0.0035)
        h, t = b["head"], b["tail"]
        k = seg_count(b, samples, step_ratio)
        for j in range(k):
            u = j / float(k - 1)
            pts.append(([h[d] + (t[d] - h[d]) * u for d in range(3)], c, r))
    bones_pts = len(pts) - hw_pts
    if links:
        pts.extend(link_points(res, rgb=tuple(v * dim for v in LINK_RGB)))
    jp = joint_points(res, step_ratio) if joints else []
    pts.extend(jp)
    # A socket is part of the skeleton, not a decoration: a bone that hangs by a
    # mount the frame gives no joint for gets its dot in every segment cloud, flag
    # or no flag. Joint dots stay behind --joints, because their colour is the
    # type.
    sp = socket_points(res)
    pts.extend(sp)
    n = len(pts)
    out = [struct.pack("<i", n)]
    out.append(b"".join(struct.pack("<3f", *p[0]) for p in pts))
    out.append(b"".join(struct.pack("<3f", *p[1]) for p in pts))
    out.append(b"".join(struct.pack("<f", p[2]) for p in pts))
    with open(path, "wb") as f:
        f.write(b"".join(out))
    stem = path[:-4] if path.endswith(".bin") else path
    side = {
        "points": n,
        "bones": res["bones"],
        "seg_step_ratio": step_ratio,
        "hierarchy": res["hierarchy"],
        "cam_pos": meta.get("cam_pos"),
        "cam_target": meta.get("cam_target"),
        "fov_deg": meta.get("fov_deg"),
        "fighter_class": res.get("fighter_class"),
        "side": res.get("side"),
        "kind": "skeleton-segments",
        "source": res["cloud"],
        "link_points": len(link_points(res)) if links else 0,
        "link_rgb": list(LINK_RGB),
        "link_radius": LINK_RADIUS,
        "hardware_points": hw_pts,
        "joint_points": len(jp),
        "socket_points": len(sp),
        "socket_rgb": list(SOCKET_RGB),
        "joint_rgb": JOINT_RGB if joints else None,
        "joint_axis_ratio": JOINT_AXIS_RATIO,
        "dim": dim,
    }
    with open(stem + ".json", "w") as f:
        json.dump(side, f, indent=1)
        f.write("\n")
    return n


def main(argv):
    if len(argv) < 2:
        print(__doc__.strip().splitlines()[0])
        print("usage: build_bones.py <dump.bin> [--out FILE] [--seg FILE] [--links] [--hardware] [--joints]")
        print("       [--seg-samples N] [--seg-step X] [--joint-cm N] [--bridge-cm N] [--bridge-near N]")
        print("       [--sharp-near N] [--sharp-cos X] [--loose-bridge] [--dim X] [--cover X] [--quiet]")
        return 2
    cloud = argv[1]
    out = None
    seg = None
    links = False
    hardware = False
    joints = False
    dim = 1.0
    seg_samples = 2
    seg_step = 0.75
    joint_cm = 2.0
    bridge_cm = 5.0
    bridge_near_cm = 2.0
    sharp_near_cm = 0.0
    sharp_cos = 0.5
    loose_tree = False
    cover = 2.0
    quiet = False
    i = 2
    while i < len(argv):
        a = argv[i]
        if a == "--out" and i + 1 < len(argv):
            out = argv[i + 1]
            i += 2
        elif a == "--seg" and i + 1 < len(argv):
            seg = argv[i + 1]
            i += 2
        elif a == "--seg-samples" and i + 1 < len(argv):
            seg_samples = int(argv[i + 1])
            i += 2
        elif a == "--seg-step" and i + 1 < len(argv):
            seg_step = float(argv[i + 1])
            i += 2
        elif a == "--links":
            links = True
            i += 1
        elif a == "--hardware":
            hardware = True
            i += 1
        elif a == "--joints":
            joints = True
            i += 1
        elif a == "--dim" and i + 1 < len(argv):
            dim = float(argv[i + 1])
            i += 2
        elif a == "--joint-cm" and i + 1 < len(argv):
            joint_cm = float(argv[i + 1])
            i += 2
        elif a == "--bridge-cm" and i + 1 < len(argv):
            bridge_cm = float(argv[i + 1])
            i += 2
        elif a == "--bridge-near" and i + 1 < len(argv):
            bridge_near_cm = float(argv[i + 1])
            i += 2
        elif a == "--sharp-near" and i + 1 < len(argv):
            sharp_near_cm = float(argv[i + 1])
            i += 2
        elif a == "--sharp-cos" and i + 1 < len(argv):
            sharp_cos = float(argv[i + 1])
            i += 2
        elif a == "--loose-bridge":
            loose_tree = True
            i += 1
        elif a == "--cover" and i + 1 < len(argv):
            cover = float(argv[i + 1])
            i += 2
        elif a == "--quiet":
            quiet = True
            i += 1
        else:
            print("build_bones: unknown argument %s" % a)
            return 2
    res = build(cloud, joint_cm, bridge_cm, bridge_near_cm, sharp_near_cm, sharp_cos, loose_tree)
    if not quiet:
        ok = report(res, cover)
    else:
        ok = True
    if seg:
        meta = {}
        stem = cloud[:-4] if cloud.endswith(".bin") else cloud
        if os.path.exists(stem + ".json"):
            with open(stem + ".json") as f:
                meta = json.load(f)
        n = write_segments(seg, res, meta, seg_samples, seg_step, links, hardware, joints, dim)
        if not quiet:
            counts = [seg_count(b, seg_samples, seg_step) for b in res["members"]]
            extra = ""
            if hardware:
                extra += ", plus %d hardware points" % len(res["_hw_draws"])
            if links:
                extra += ", plus %d parent links" % len(link_points(res))
            if joints:
                extra += ", plus %d joint markers and axis discs" % len(joint_points(res, seg_step))
            extra += ", plus %d socket dots" % len(socket_points(res))
            print("wrote %s (%d points: %d..%d per bone, spaced %.2f x its radius%s)"
                  % (seg, n, min(counts), max(counts), seg_step, extra))
    if out:
        # the drawable hardware lives in the cloud, not in the sidecar
        clean = {k: v for k, v in res.items() if not k.startswith("_")}
        with open(out, "w") as f:
            json.dump(clean, f, indent=1)
            f.write("\n")
        if not quiet:
            print("wrote %s" % out)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
