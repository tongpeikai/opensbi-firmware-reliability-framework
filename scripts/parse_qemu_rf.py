#!/usr/bin/env python3
"""Extract bounded RF records and boot facts from a QEMU serial log."""
import json, re, sys

out = {"file": sys.argv[1], "booted": False, "harts": None,
       "payload": False, "ecalls": [], "events": []}
data = open(sys.argv[1], encoding="utf-8", errors="replace").read()
out["booted"] = "OpenSBI v" in data
out["payload"] = "Test payload running" in data
m = re.search(r"Platform HART Count\s+:\s+(\d+)", data)
if m: out["harts"] = int(m.group(1))
for m in re.finditer(r"RF: ecall ext=(0x[0-9a-f]+) fid=(0x[0-9a-f]+) n=(\d+) err=(\d+) total=(\d+)", data):
    out["ecalls"].append({"ext":m.group(1), "fid":m.group(2), "calls":int(m.group(3)), "errors":int(m.group(4)), "total_ticks":int(m.group(5))})
for m in re.finditer(r"RF: event=(\d+) n=(\d+)", data):
    out["events"].append({"event":int(m.group(1)), "count":int(m.group(2))})
print(json.dumps(out, indent=2))
