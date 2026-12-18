import json
v = dgj_load("/tmp/sm.json")
print("cmp2", drygon_strord(dgj_k[2], "bones_declared"))
i = 0
while i < dgj_n:
    print("i", i, "t", dgj_t[i], "p", dgj_p[i], "k", dgj_k[i], "c", (drygon_strord(dgj_k[i], "bones_declared") == 0))
    i = i + 1
