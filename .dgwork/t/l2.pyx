def f(n):
    out = []
    for i in range(n):
        out.append(i * 2)
    return out

ys = f(3)
print(len(ys))
for y in ys:
    print(y)
