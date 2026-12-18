bags = {}

def f(k, v):
    bags.setdefault(k, []).append(v)

f("a", 1)
f("a", 2)
f("b", 7)
print(len(bags))
for x in bags["a"]:
    print(x)
print(len(bags["a"]))
