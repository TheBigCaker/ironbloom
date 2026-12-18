xs = []
def f():
    xs.append(1)
    return len(xs)
print(f())
print(len(xs))
