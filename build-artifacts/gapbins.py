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

CELL = 0.02
grid = {}
for p in hw:
    k = (int(math.floor(p[0]/CELL)), int(math.floor(p[1]/CELL)), int(math.floor(p[2]/CELL)))
    grid.setdefault(k, []).append(p)

def has(p, r):
    r2 = r*r
    c = (int(math.floor(p[0]/CELL)), int(math.floor(p[1]/CELL)), int(math.floor(p[2]/CELL)))
    for i in range(c[0]-1, c[0]+2):
        for j in range(c[1]-1, c[1]+2):
            for k in range(c[2]-1, c[2]+2):
                for q in grid.get((i, j, k), ()):
                    if (p[0]-q[0])**2+(p[1]-q[1])**2+(p[2]-q[2])**2 <= r2:
                        return True
    return False

ends = [(b['head'], b['id']) for b in bones] + [(b['tail'], b['id']) for b in bones]
bins = Counter()
hits = Counter()
for i in range(len(ends)):
    for k in range(i+1, len(ends)):
        if ends[i][1] == ends[k][1]:
            continue
        a, b = ends[i][0], ends[k][0]
        gap = math.dist(a, b)
        if gap > 0.12:
            continue
        key = int(gap * 100)
        bins[key] += 1
        m = [(a[t]+b[t])/2 for t in range(3)]
        if has(m, 0.02):
            hits[key] += 1
print('gap cm  pairs  with a part within 2 cm of the middle  share')
for key in sorted(bins):
    print('%4.0f-%3.0f  %5d  %5d  %5.1f%%' % (key, key+1, bins[key], hits[key], 100.0*hits[key]/bins[key]))
