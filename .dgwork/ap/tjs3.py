import json
meta = json.load(open("/tmp/sm.json"))
print("id", meta)
print("decl", dgj_get(meta, "bones_declared"))
print("nmem", dgj_len(dgj_get(meta, "members")))
