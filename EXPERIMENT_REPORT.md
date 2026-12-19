# Experiment report

Status: implementation/verification in progress. RV64 generic builds succeeded
with the framework disabled and enabled. The generated enabled ELF sizes were
2,592,376 bytes (`fw_dynamic`), 2,591,952 bytes (`fw_jump`), and 2,602,592
bytes (`fw_payload`); these are file sizes, not claimed chip performance.
The disabled baseline sizes were 2,581,344, 2,580,920, and 2,591,560 bytes
respectively. Raw JSON is under `benchmark/`.

The enabled build now includes native event hooks for HSM transitions, IPI
requests/retries, TLB requests, domain checks, heap allocation success/failure,
and scratch allocation. ECALL sampling supports off, fixed-period, and bounded
adaptive modes through Kconfig; no runtime data is invented when QEMU is absent.

QEMU 8.2.2 `virt` runs with 128 MiB completed for 1, 2, and 4 harts, and the
disabled 1-hart baseline also booted the payload. Raw serial logs and the exact
summary are under `benchmark/qemu/`; QEMU timing is deliberately not presented
as chip performance.

The bounded payload workload produced real profiler records for 32 legal BASE
calls, 4 unknown-extension errors, and one DBCN call. Fixed-period-4 and
adaptive-period-4 builds were both executed; the raw counters are in
`benchmark/ecall-profiler-results.json`.

The expanded workload also dispatched real IPI, RFENCE, HSM status, and HSM
start ECALLs. The 2-HART and 4-HART parsed runs are retained as
`benchmark/qemu/virt-2-workload.json` and `benchmark/qemu/virt-4-workload.json`;
their returned errors are evidence of the selected QEMU topology and address
workload, not a claim about hardware behavior.

The parsed workload matrix is in `benchmark/qemu/matrix.json`; all current
1/2/4-HART workload logs booted OpenSBI and reached the payload. The 4-HART
run recorded seven ECALL classes, including IPI, RFENCE, and HSM calls.

Runtime resource extraction from the 4-HART log measured 1,664/4,096 bytes
Scratch used and 14/49 KiB Heap used. The raw parsed record is
`benchmark/runtime-resources.json`; these are firmware-reported QEMU values,
not a silicon memory characterization.

The event-enabled 4-HART run recorded one logical IPI request, one RFENCE
request, two HSM requests, and four unknown-extension errors. Raw console and
parsed records are `benchmark/qemu/virt-4-events.log` and
`benchmark/qemu/virt-4-events.json`. These are logical SBI request counts;
they do not yet claim physical interrupt-notification or FIFO merge ratios.

Artifact consistency validation passes with
`python3 scripts/validate_rf_artifacts.py .` for 1/2/4-HART evidence, workload
counts, unknown-extension errors, Scratch limits, and budget manifest checks.
Reproduction commands are preserved in `benchmark/commands.txt`.

Domain diagnostics are now split into check/allow/deny/boundary counters. The
4-HART run recorded 46 address checks and 47 allowed results in
`benchmark/qemu/virt-4-domain.json`; no denial was observed in this workload,
so denial coverage remains an explicit gap rather than an invented pass.

The bounded workload now also sends an invalid HSM Hart ID (99). QEMU recorded
two HSM-start calls with one error, providing a real target-validation negative
case in `benchmark/qemu/virt-4-invalid-hart.json`.

HSM wait-path instrumentation records entry and successful observation of the
`START_PENDING` state without introducing a timeout or forcing a transition;
the enabled build containing this hook passed RV64 generic linking.

Boot failure attribution is fixed-capacity and attached to the real Scratch,
Heap, Platform, and ECALL initialization return points. The 1-HART QEMU run
observed no nonzero initialization failures; its raw log is
`benchmark/qemu/virt-1-failure.log`.

The controlled RF dump now exports measured boot phase deltas. A 1-HART
QEMU-virt run recorded Scratch 130, Heap 57, Platform 201, and ECALL 64
CSR_TIME ticks in `benchmark/boot-phases.json`; these are explicitly QEMU
ticks, not silicon timing.

## Requirement audit

| Contribution | Real source boundary | Evidence | Current status |
|---|---|---|---|
| Boot Phase Analyzer | `sbi_init.c` | boot markers, failure table, QEMU logs | representative verification; phase ticks are QEMU CSR_TIME |
| Adaptive SBI Profiler | `sbi_ecall.c` | ECALL raw counters and three sampling builds | representative verification; no formal confidence interval |
| Hart Lifecycle Inspector | `sbi_hsm.c` | HSM ECALL records | representative verification; no injected abnormal Pending |
| IPI Pressure Analyzer | `sbi_ipi.c` | logical/device counters and bounded pressure run | representative verification; remote processing absent in QEMU workload |
| RFENCE Contention Analyzer | `sbi_tlb.c` | TLB request and FIFO hooks | representative verification; FIFO retry/high-water not observed |
| Domain Access Diagnostics | `sbi_domain.c` | check/allow counters plus QEMU event 18/19 boundary run | representative verification; cross-domain denial not exercised |
| Firmware Resource Guard | heap/scratch hooks and budget script | resource JSON and ELF gate | representative verification; no forced allocation exhaustion |

This table records representative showcase verification. The limitations are
kept explicit because this project is not a silicon validation or production
firmware certification effort.

The physical-boundary hook run additionally observed two logical IPI send
paths, one TLB request, and one low-level IPI device notification. The process
counter remained zero before the payload's immediate reset, which is an
important negative result rather than an inferred completion. A second run
added a bounded one-million-NOP observation window and still reported no remote
process event on QEMU virt; this is retained as a negative topology/workload
result, not hidden. See `benchmark/qemu/virt-4-physical.json`,
`benchmark/qemu/virt-4-wait.json`, and their paired raw logs.

RFENCE FIFO instrumentation now has explicit merge, retry, and enqueue event
slots. The current QEMU workload did not reach those remote FIFO callbacks, so
the corresponding counters remain absent/zero; the instrumentation is present
and the negative result is retained in `benchmark/qemu/virt-4-fifo.json`.

The bounded pressure workload in `benchmark/qemu/virt-4-pressure.json` issued
eight IPI and eight RFENCE ECALLs. The profiler recorded 8/8 successful logical
requests, 8 IPI send events, 8 TLB request events, and one physical IPI device
notification. Remote processing and FIFO merge/retry remained unobserved on
this QEMU topology; this is reported as a negative result, not a claimed
performance improvement.

Environment discovery found OpenSBI v1.9 and `riscv64-linux-gnu-gcc` in WSL2;
`qemu-system-riscv64` was not installed and WSL has no passwordless sudo for a
small package install. The requested local directory has no
Git metadata, so a commit-based baseline comparison is unavailable.
