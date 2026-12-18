bags = {}

def f(k, v):
    bags.setdefault(k, []).append(v)

f("a", 1)
f("a", 2)
print(len(bags))
