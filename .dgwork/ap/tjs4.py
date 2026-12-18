import json
v = dgj_load("/tmp/sm.json")
print("n", dgj_n)
print("len", dgj_len(v))
print("t1", dgj_t[1], "p1", dgj_p[1])
print("t2", dgj_t[2], "p2", dgj_p[2], "k2", dgj_k[2])
print("t3", dgj_t[3], "p3", dgj_p[3], "k3", dgj_k[3])
print("ord", drygon_strord("ab", "ab"))
print("get", dgj_get(v, "bones_declared"))
