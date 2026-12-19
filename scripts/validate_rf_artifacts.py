#!/usr/bin/env python3
"""Bounded artifact checks; this does not claim silicon performance."""
import json, pathlib, sys
root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".")
fail = []
matrix = json.loads((root / "benchmark/qemu/matrix.json").read_text())
seen = {x.get("harts") for x in matrix if x.get("booted") and x.get("payload")}
for n in (1, 2, 4):
    if n not in seen: fail.append(f"missing booted payload evidence for {n} harts")
prof = json.loads((root / "benchmark/ecall-profiler-results.json").read_text())
if prof["workload"]["base_get_spec_version"] != 32: fail.append("workload count mismatch")
if not any(x["errors"] for x in prof["mode_0_off_or_full"] if x["ext"] == "0xdead"):
    fail.append("unknown extension error evidence missing")
res = json.loads((root / "benchmark/runtime-resources.json").read_text())
if res.get("scratch_bytes", {}).get("used", 999999) > 4096:
    fail.append("scratch budget exceeded")
budget = json.loads((root / "benchmark/resource-budget.json").read_text())
if budget["limits_bytes"]["text"] != 1048576: fail.append("unexpected budget manifest")
boundary = json.loads((root / "benchmark/qemu/virt-4-domain-boundary.json").read_text())
events = {x["event"]: x["count"] for x in boundary.get("events", [])}
if events.get(18, 0) < 1: fail.append("zero-length domain boundary evidence missing")
if events.get(19, 0) < 1: fail.append("address-overflow domain boundary evidence missing")
analysis = json.loads((root / "benchmark/profiler-analysis.json").read_text())
if set(analysis.get("modes", {})) != {"mode_0_off_or_full", "mode_1_fixed_period_4", "mode_2_adaptive_period_4"}:
    fail.append("profiler mode analysis incomplete")
if fail:
    print("FAIL")
    print("\n".join(fail))
    sys.exit(1)
print(json.dumps({"status":"pass", "harts":sorted(seen), "checks":8}, indent=2))
