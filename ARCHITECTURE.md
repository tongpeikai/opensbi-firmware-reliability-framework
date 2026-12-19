# Firmware Reliability Framework architecture

This tree contains an experimental, build-time-disabled diagnostic layer for
OpenSBI v1.9. It is intentionally a library hook, not a new SBI ABI.

`lib/sbi/sbi_ecall.c:sbi_ecall_handler()` records bounded `(extension,function)`
call/error/latency data. `lib/sbi/sbi_init.c:sbi_init()` marks the real entry
path. `sbi_hsm.c`, `sbi_ipi.c`, `sbi_tlb.c`, `sbi_domain.c`, `sbi_heap.c`, and
`sbi_scratch.c` emit bounded event counters at their existing native APIs.
`lib/sbi/sbi_rf.c` uses a fixed 32-slot table and eight latency buckets;
there is no dynamic allocation or hot-path console output. `CONFIG_SBI_RF=n`
provides empty inline-equivalent functions and preserves the upstream path.

These hooks are the integration foundation; detailed per-event attribution,
sampling modes, QEMU payload tests, and resource-budget enforcement remain
required before full framework completion. No synthetic standalone
implementation is used.
