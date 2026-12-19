#!/usr/bin/env python3
"""Derive bounded profiler coverage/error metrics from recorded raw runs."""
import json, pathlib, sys

root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".")
raw = json.loads((root / "benchmark/ecall-profiler-results.json").read_text())
expected = {
    ("0x4442434e", "0x0"): raw["workload"]["dbcn_console_write"],
    ("0x10", "0x0"): raw["workload"]["base_get_spec_version"],
    ("0xdead", "0x0"): raw["workload"]["unknown_extension"],
}
out = {"source": "benchmark/ecall-profiler-results.json", "modes": {}}
for name in ("mode_0_off_or_full", "mode_1_fixed_period_4", "mode_2_adaptive_period_4"):
    rows = {(r["ext"], r["fid"]): r for r in raw[name]}
    metrics = []
    for key, total in expected.items():
        observed = rows.get(key, {}).get("calls", 0)
        metrics.append({"ext": key[0], "fid": key[1], "expected_calls": total,
                        "sampled_calls": observed,
                        "sample_rate": (observed / total) if total else 0.0,
                        "count_error": observed - total,
                        "absolute_count_error": abs(observed - total)})
    out["modes"][name] = {"metrics": metrics,
                           "observed_calls": sum(x["sampled_calls"] for x in metrics),
                           "expected_calls": sum(x["expected_calls"] for x in metrics),
                           "sampling_note": "unknown calls are sampled records, not inferred calls"}
out["limitations"] = [
    "QEMU CSR_TIME ticks are not silicon latency",
    "raw runs do not isolate instrumentation overhead with a cycle-counter control",
    "adaptive mode is the recorded bounded policy, not a statistical confidence estimate",
]
(root / "benchmark/profiler-analysis.json").write_text(json.dumps(out, indent=2) + "\n")
print(json.dumps(out, indent=2))
