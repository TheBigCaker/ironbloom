import json
meta = json.load(open("/tmp/sm.json"))
print("declared", meta["bones_declared"])
print("members", len(meta["members"]))
for m in meta["members"]:
    print("", m["bone"])
    print("0", m["points"])
