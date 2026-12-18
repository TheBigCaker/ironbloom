d = {}
d.setdefault("a", []).append(1)
d.setdefault("a", []).append(2)
d.setdefault("b", []).append(3)
for g, ms in sorted(d.items()):
    print(g, len(ms))
