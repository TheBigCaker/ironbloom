import json, math, sys
d = json.load(open('/tmp/up/ib/frame.bones.json'))
bones = d['members']
joints = d['joints']
byid = {b['id']: b for b in bones}

def dist(p, q):
    return math.sqrt(sum((p[k]-q[k])**2 for k in range(3)))

def seg_dist(p, a, b):
    ab = [b[k]-a[k] for k in range(3)]
    ap = [p[k]-a[k] for k in range(3)]
    L2 = sum(c*c for c in ab)
    if L2 <= 1e-18:
        return dist(p, a), 0.0
    t = sum(ab[k]*ap[k] for k in range(3))/L2
    t = max(0.0, min(1.0, t))
    q = [a[k]+ab[k]*t for k in range(3)]
    return dist(p, q), t

adj = {b['id']: set() for b in bones}
for j in joints:
    ids = j['bones']
    for i in ids:
        for k in ids:
            if i != k:
                adj[i].add(k)

def comps(adj):
    seen = set(); out = []
    for s in sorted(adj):
        if s in seen: continue
        st = [s]; seen.add(s); c = []
        while st:
            u = st.pop(); c.append(u)
            for v in adj[u]:
                if v not in seen:
                    seen.add(v); st.append(v)
        out.append(sorted(c))
    return sorted(out, key=len, reverse=True)

c = comps(adj)
print('joint-graph components:', len(c), 'sizes', [len(x) for x in c[:10]])
print('largest component groups:', sorted({byid[i]['group'] for i in c[0]}))

tol = 0.02
shaft = {b['id']: set() for b in bones}
n_contact = 0
for b in bones:
    for end in ('head', 'tail'):
        p = b[end]
        for o in bones:
            if o['id'] == b['id']: continue
            dd, t = seg_dist(p, o['head'], o['tail'])
            if dd <= tol:
                shaft[b['id']].add(o['id'])
                shaft[o['id']].add(b['id'])
                n_contact += 1
print('shaft contacts:', n_contact)

both = {i: adj[i] | shaft[i] for i in adj}
c2 = comps(both)
print('joint+shaft components:', len(c2), 'sizes', [len(x) for x in c2[:10]])
print('largest groups:', sorted({byid[i]['group'] for i in c2[0]}))
for comp in c2[:6]:
    print('  comp', len(comp), sorted({byid[i]['group'] for i in comp}))
for comp in c2[1:]:
    print('  loose', len(comp), [(i, byid[i]['group']) for i in comp[:8]])
