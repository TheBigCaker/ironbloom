bags = {}

def f(k, v):
    bags.setdefault(k, []).append(v)

f("b", 7)
f("a", 1)
f("a", 2)
for g, ms in sorted(bags.items()):
    print(g, len(ms))
