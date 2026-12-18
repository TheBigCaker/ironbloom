import json, math, struct

raw = open('/tmp/up/ib/frame.bin', 'rb').read()
n = struct.unpack('<i', raw[:4])[0]
flat = struct.unpack('<%df' % (n * 7), raw[4:])
pts = [(flat[3*i], flat[3*i+1], flat[3*i+2]) for i in range(n)]
ids = struct.unpack('<%di' % n, open('/tmp/up/ib/frame.bone.bin', 'rb').read())
hw = [pts[i] for i in range(n) if ids[i] == 0]

d = json.load(open('/tmp/up/ib/frame.bones.json'))
bones = d['members']
byid = {b['id']: b for b in bones}
contacts = d['joints']

CELL = 0.03
grid = {}
for p in hw:
    k = (int(math.floor(p[0]/CELL)), int(math.floor(p[1]/CELL)), int(math.floor(p[2]/CELL)))
    grid.setdefault(k, []).append(p)

def has_hw(p, r):
    r2 = r*r
    cx, cy, cz = (int(math.floor(p[0]/CELL)), int(math.floor(p[1]/CELL)), int(math.floor(p[2]/CELL)))
    for i in range(cx-1, cx+2):
        for j in range(cy-1, cy+2):
            for k in range(cz-1, cz+2):
                for q in grid.get((i, j, k), ()):
                    if (p[0]-q[0])**2 + (p[1]-q[1])**2 + (p[2]-q[2])**2 <= r2:
                        return True
    return False

ends = []
for b in bones:
    ends.append((b['head'], b['id']))
    ends.append((b['tail'], b['id']))

GROUPS = {'torso': None, 'pelvis': 'torso', 'neck': 'torso', 'head': 'neck',
          'upper': 'torso', 'fore': 'upper', 'hand': 'fore',
          'thigh': 'pelvis', 'knee': 'thigh', 'shin': 'knee', 'foot': 'shin'}

for maxcm, nearcm in ((0.04, 0.02), (0.05, 0.02), (0.06, 0.03), (0.08, 0.03), (0.10, 0.03)):
    pairs = {}
    tested = 0
    for i in range(len(ends)):
        for k in range(i+1, len(ends)):
            if ends[i][1] == ends[k][1]:
                continue
            a, b = ends[i][0], ends[k][0]
            dd = (a[0]-b[0])**2 + (a[1]-b[1])**2 + (a[2]-b[2])**2
            if dd > maxcm*maxcm:
                continue
            tested += 1
            key = (min(ends[i][1], ends[k][1]), max(ends[i][1], ends[k][1]))
            m = [(a[t]+b[t])/2 for t in range(3)]
            if not has_hw(m, nearcm):
                continue
            if key not in pairs or dd < pairs[key][0]:
                pairs[key] = (dd, m)
    # drop a bridge already covered by a contact
    contact_pairs = set()
    for j in contacts:
        ids2 = j['bones']
        for x in ids2:
            for y in ids2:
                if x != y:
                    contact_pairs.add((min(x, y), max(x, y)))
    bridges = {k: v for k, v in pairs.items() if k not in contact_pairs}
    jlink = {b['id']: set() for b in bones}
    for j in contacts:
        for x in j['bones']:
            for y in j['bones']:
                if x != y:
                    jlink[x].add(y)
    for (x, y) in bridges:
        jlink[x].add(y)
        jlink[y].add(x)
    root = 24
    parent = {root: None}
    how = {root: 'root'}
    order = sorted(range(1, 207), key=lambda b: (0 if byid[b]['group'] == 'torso' else 1, b))
    # same processing order as the tool: group chain order, then id
    def depth(g):
        dd = 0
        seen = set()
        while g in GROUPS and GROUPS[g] and g not in seen:
            seen.add(g); g = GROUPS[g]; dd += 1
        return dd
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
            return min(min(math.dist(b[e], byid[a]['head']), math.dist(b[e], byid[a]['tail']))
                       if False else math.dist(b[e], byid[a]['centroid'])
                       for e in ('head', 'tail') for a in anchor)
        mem = sorted(mem, key=ad)
        for bid in mem:
            if bid in parent:
                continue
            same = [x for x in mem if x in parent and x != bid]
            pg = byid[bid]['group']
            pg = GROUPS.get(pg) or 'torso'
            plinked = [x for x in anchor if x in jlink[bid]]
            slinked = [x for x in same if x in jlink[bid]]
            if plinked:
                pool, kind = plinked, 'joint'
            elif slinked:
                pool, kind = slinked, 'joint'
            else:
                pool, kind = anchor, 'group'
            b = byid[bid]
            def dd2(o):
                oo = byid[o]
                return min(math.dist(b[e], oo['centroid']) for e in ('head', 'tail'))
            parent[bid] = min(pool, key=dd2)
            how[bid] = kind
    joint_links = sum(1 for b in how if how[b] == 'joint')
    print('max %.2f near %.2f: pairs within %.0f cm %4d  bridges %4d  joints %4d  joint links %3d of 205'
          % (maxcm, nearcm, maxcm*100, tested, len(bridges), len(contacts)+len(bridges), joint_links))
