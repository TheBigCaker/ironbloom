g = []

def f():
    g.append({"a": 1})
    g.append({"a": 2})
    return len(g)

print(f())
print(len(g))
