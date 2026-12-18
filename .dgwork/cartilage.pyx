import json, math, struct

raw = open('/tmp/up/ib/frame.bin', 'rb').read()
n = struct.unpack('<i', raw[:4])[0]
flat = struct.unpack('<%df' % (n * 7), raw[4:])
pts = [(flat[3*i], flat[3*i+1], flat[3*i+2]) for i in range(n)]
ids = struct.unpack('<%di' % n, open('/tmp/up/ib/frame.bone.bin', 'rb').read())
hw = [pts[i] for i in range(n) if ids[i] == 0]
print('points %d  bone %d  hardware %d' % (n, n - len(hw), len(hw)))

d = json.load(open('/tmp/up/ib/frame.bones.json'))
bones = d['members']
joints = d['joints']

def d2(p, q):
    return (p[0]-q[0])**2 + (p[1]-q[1])**2 + (p[2]-q[2])**2

# 1. hardware at the joints
tol = 0.02
near = 0
for j in joints:
    c = j['at']
    k = sum(1 for p in hw if d2(p, c) <= tol*tol)
    near += k
print('hardware within 2 cm of a joint: %d of %d (%.1f%%)' % (near, len(hw), 100.0*near/len(hw)))

# 2. hardware at the bone ends
ends = []
for b in bones:
    ends.append((b['head'], b['id'], 'head'))
    ends.append((b['tail'], b['id'], 'tail'))
withhw = 0
for p, bid, e in ends:
    if any(d2(q, p) <= tol*tol for q in hw):
        withhw += 1
print('bone ends with hardware within 2 cm: %d of %d' % (withhw, len(ends)))

# 3. bone-end pairs that are close, and whether hardware sits between them
pairs = 0
bridged = 0
for i in range(len(ends)):
    for k in range(i+1, len(ends)):
        if ends[i][1] == ends[k][1]:
            continue
        a, b = ends[i][0], ends[k][0]
        if d2(a, b) > 0.08*0.08:
            continue
        pairs += 1
        m = [(a[t]+b[t])/2 for t in range(3)]
        if any(d2(q, m) <= 0.03*0.03 for q in hw):
            bridged += 1
print('bone-end pairs within 8 cm: %d;  with hardware within 3 cm of the midpoint: %d (%.0f%%)'
      % (pairs, bridged, 100.0*bridged/pairs if pairs else 0))
