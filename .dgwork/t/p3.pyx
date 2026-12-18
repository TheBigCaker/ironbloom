import json
meta = json.load(open("/tmp/ib-frame.json"))
print(meta["bones_declared"])
print(len(meta["members"]))
