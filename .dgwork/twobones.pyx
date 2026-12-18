import json, math, struct
from collections import Counter

raw = open('/tmp/up/ib/frame.bin', 'rb').read()
n = struct.unpack('<i', raw[:4])[0]
flat = struct.unpack('<%df' % (n * 7), raw[4:])
pts = [(flat[3*i], flat[3*i+1], flat[3*i+2]) for i in range(n)]
ids = struct.unpack('<%di' % n, open('/tmp/up/ib/frame.bone.bin', 'rb').read())
hw = [pts[i] for i in range(n) if ids[i] == 0]
d = json.load(open('/tmp/up/ib/frame.bones.json'))
bones = d['members']
byid = {b['id']: b for b in bones}
segs = [(b['id'], b['head'], b['tail']) for b in bones]

def seg_dist(p, a, b):
    ab = (b[0]-a[0], b[1]-a[1], b[2]-a[2])
    ap = (p[0]-a[0], p[1]-a[1], p[2]-a[2])
    l2 = ab[0]*ab[0]+ab[1]*ab[1]+ab[2]*ab[2]
    if l2 <= 1e-18:
        return math.dist(p, a)
    t = (ab[0]*ap[0]+ab[1]*ap[1]+ab[2]*ap[2])/l2
    t = 0.0 if t < 0.0 else (1.0 if t > 1.0 else t)
    q = (a[0]+ab[0]*t, a[1]+ab[1]*t, a[2]+ab[2]*t)
    return math.dist(p, q)

for near in (0.02, 0.03):
    pairs = Counter()
    both = 0
    for p in hw:
        ds = sorted((seg_dist(p, h, t), bid) for bid, h, t in segs)
        if ds[1][0] <= near:
            pairs[(min(ds[0][1], ds[1][1]), max(ds[0][1], ds[1][1]))] += 1
            both += 1
    print('near %.2f: hardware within it of two bones: %d  pairs: %d' % (near, both, len(pairs)))
    shares = Counter()
    for k, v in pairs.items():
        shares[v if v < 5 else 5] += 1
    print('  parts per pair:', dict(sorted(shares.items())))
    # gap between the two bones, and group pairs
    gaps = []
    for (x, y) in pairs:
        bx, by = byid[x], byid[y]
        g = min(min(math.dist(bx[e], by) if False else 0 for e in ('head',)) * 0, 0)
        g = min(seg_dist(bx[e], by['head'], by['tail']) if False else 1e9 for e in ('head',))
        # end-to-end gap, both ways
        g = min(math.dist(bx[e], by[f]) for e in ('head', 'tail') for f in ('head', 'tail'))
        gaps.append(g)
    gaps.sort()
    k2 = len(gaps)
    print('  gap p10 %.3f p50 %.3f p90 %.3f max %.3f' % (gaps[k2//10], gaps[k2//2], gaps[k2*9//10], gaps[-1]))
    cc = Counter((min(byid[x]['group'], byid[y]['group']), max(byid[x]['group'], byid[y]['group'])) for (x, y) in pairs)
    print('  top group pairs:', cc.most_common(6))
