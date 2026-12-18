import json, math, struct
from collections import Counter

raw = open('/tmp/up/ib/frame.bin', 'rb').read()
n = struct.unpack('<i', raw[:4])[0]
flat = struct.unpack('<%df' % (n * 7), raw[4:])
pts = [(flat[3*i], flat[3*i+1], flat[3*i+2]) for i in range(n)]
ids = struct.unpack('<%di' % n, open('/tmp/up/ib/frame.bone.bin', 'rb').read())
hw = [(pts[i], ids[i]) for i in range(n) if ids[i] == 0]

d = json.load(open('/tmp/up/ib/frame.bones.json'))
bones = d['members']
byid = {b['id']: b for b in bones}
contacts = d['joints']

# step 1 owner: nearest bone segment (recompute cheaply, pruned)
def seg_dist(p, a, b):
    ab = [b[k]-a[k] for k in range(3)]
    ap = [p[k]-a[k] for k in range(3)]
    l2 = sum(c*c for c in ab)
    if l2 <= 1e-18:
        return math.dist(p, a)
    t = max(0.0, min(1.0, sum(ab[k]*ap[k] for k in range(3))/l2))
    return math.dist(p, [a[k]+ab[k]*t for k in range(3)])

owner = []
for p, _ in hw:
    best = min(bones, key=lambda b: seg_dist(p, b['head'], b['tail']))
    owner.append(best['id'])

CELL = 0.03
grid = {}
for (p, _), o in zip(hw, owner):
    k = (int(math.floor(p[0]/CELL)), int(math.floor(p[1]/CELL)), int(math.floor(p[2]/CELL)))
    grid.setdefault(k, []).append((p, o))

def hw_near(p, r, owners=None):
    r2 = r*r
    cx, cy, cz = (int(math.floor(p[0]/CELL)), int(math.floor(p[1]/CELL)), int(math.floor(p[2]/CELL)))
    for i in range(cx-1, cx+2):
        for j in range(cy-1, cy+2):
            for k in range(cz-1, cz+2):
                for q, o in grid.get((i, j, k), ()):
                    if owners is not None and o not in owners:
                        continue
                    if (p[0]-q[0])**2 + (p[1]-q[1])**2 + (p[2]-q[2])**2 <= r2:
                        return True
    return False

ends = [(b['head'], b['id']) for b in bones] + [(b['tail'], b['id']) for b in bones]
contact_pairs = set()
for j in contacts:
    for x in j['bones']:
        for y in j['bones']:
            if x != y:
                contact_pairs.add((min(x, y), max(x, y)))

GROUPS = {'torso': None, 'pelvis': 'torso', 'neck': 'torso', 'head': 'neck',
          'upper': 'torso', 'fore': 'upper', 'hand': 'fore',
          'thigh': 'pelvis', 'knee': 'thigh', 'shin': 'knee', 'foot': 'shin'}

def depth(g):
    dd = 0
    seen = set()
    while g in GROUPS and GROUPS[g] and g not in seen:
        seen.add(g); g = GROUPS[g]; dd += 1
    return dd

for maxcm, nearcm, own in ((0.05, 0.02, False), (0.06, 0.03, False), (0.08, 0.03, False),
                           (0.05, 0.02, True), (0.06, 0.03, True), (0.08, 0.03, True)):
    pairs = {}
    for i in range(len(ends)):
        for k in range(i+1, len(ends)):
            if ends[i][1] == ends[k][1]:
                continue
            a, b = ends[i][0], ends[k][0]
            dd = (a[0]-b[0])**2 + (a[1]-b[1])**2 + (a[2]-b[2])**2
            if dd > maxcm*maxcm:
                continue
            key = (min(ends[i][1], ends[k][1]), max(ends[i][1], ends[k][1]))
            if key in contact_pairs:
                continue
            m = [(a[t]+b[t])/2 for t in range(3)]
            if not hw_near(m, nearcm, {key[0], key[1]} if own else None):
                continue
            if key not in pairs or dd < pairs[key]:
                pairs[key] = dd
    jlink = {b['id']: set() for b in bones}
    for j in contacts:
        for x in j['bones']:
            for y in j['bones']:
                if x != y:
                    jlink[x].add(y)
    for (x, y) in pairs:
        jlink[x].add(y); jlink[y].add(x)
    root = 24
    parent = {root: None}
    how = {root: 'root'}
    for g in sorted({b['group'] for b in bones}, key=lambda k: (depth(k), str(k))):
        mem = [b['id'] for b in bones if b['group'] == g]
        if g == byid[root]['group']:
            anchor = [root]
        else:
            pg = GROUPS.get(g) or 'torso'
            anchor = [b['id'] for b in bones if b['group'] == pg and b['id'] in parent]
            if not anchor:
                anchor = [b['id'] for b in parent]
        def ad(bid):
            b = byid[bid]
            return min(math.dist(b[e], byid[a]['centroid']) for e in ('head', 'tail') for a in anchor)
        mem = sorted(mem, key=ad)
        for bid in mem:
            if bid in parent:
                continue
            same = [x for x in mem if x in parent and x != bid]
            plinked = [x for x in anchor if x in jlink[bid]]
            slinked = [x for x in same if x in jlink[bid]]
            if plinked:
                pool, kind = plinked, 'joint'
            elif slinked:
                pool, kind = slinked, 'joint'
            else:
                pool, kind = anchor, 'group'
            b = byid[bid]
            parent[bid] = min(pool, key=lambda o: min(math.dist(b[e], byid[o]['centroid']) for e in ('head', 'tail')))
            how[bid] = kind
    cc = Counter((min(byid[x]['group'], byid[y]['group']), max(byid[x]['group'], byid[y]['group']))
                 for (x, y) in pairs)
    jl = sum(1 for b in how if how[b] == 'joint')
    print('max %.2f near %.2f owner=%s: bridges %4d  joints %4d  joint links %3d of 205  top pairs %s'
          % (maxcm, nearcm, own, len(pairs), len(contacts)+len(pairs), jl, cc.most_common(4)))
