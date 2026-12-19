#!/usr/bin/env python3
import json, re, sys
d = open(sys.argv[1], encoding='utf-8', errors='replace').read()
out = {'file': sys.argv[1]}
m = re.search(r'Firmware Heap Size\s+:\s+(\d+) KB \(total\), (\d+) KB \(reserved\), (\d+) KB \(used\), (\d+) KB \(free\)', d)
if m: out['heap_kb'] = dict(zip(('total','reserved','used','free'), map(int, m.groups())))
m = re.search(r'Firmware Scratch Size\s+:\s+(\d+) B \(total\), (\d+) B \(used\), (\d+) B \(free\)', d)
if m: out['scratch_bytes'] = dict(zip(('total','used','free'), map(int, m.groups())))
print(json.dumps(out, indent=2))
