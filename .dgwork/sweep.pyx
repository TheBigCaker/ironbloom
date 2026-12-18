import json, math
d = json.load(open('/tmp/up/ib/frame.bones.json'))
bones = d['members']
byid = {b['id']: b for b in bones}

def dist(p, q):
    return math.sqrt(sum((p[k]-q[k])**2 for k in range(3)))

def seg_dist(p, a, b):
    ab = [b[k]-a[k] for k in range(3)]
    ap = [p[k]-a[k] for k in range(3)]
    L2 = sum(c*c for c in ab)
    if L2 <= 1e-18:
        return dist(p, a)
    t = sum(ab[k]*ap[k] for k in range(3))/L2
    t = max(0.0, min(1.0, t))
    q = [a[k]+ab[k]*t for k in range(3)]
    return dist(p, q)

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

for tol in (0.02, 0.03, 0.05, 0.08, 0.12):
    adj = {b['id']: set() for b in bones}
    for b in bones:
        for end in ('head', 'tail'):
            p = b[end]
            for o in bones:
                if o['id'] == b['id']: continue
                if seg_dist(p, o['head'], o['tail']) <= tol:
                    adj[b['id']].add(o['id']); adj[o['id']].add(b['id'])
    c = comps(adj)
    print('tol %.2f  components %3d  largest %3d  groups in largest %s'
          % (tol, len(c), len(c[0]), sorted({byid[i]['group'] for i in c[0]})))
