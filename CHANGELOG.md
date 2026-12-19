# Changelog

## Unreleased

- Added the default-off `CONFIG_SBI_RF` bounded ECALL telemetry hook.
- Added a real `sbi_init()` entry hook and architecture/status documentation.
- Added representative QEMU 1/2/4-Hart validation, bounded IPI/RFENCE pressure,
  Domain zero-length/overflow evidence, and profiler coverage analysis.
- Retained explicit limitations for QEMU-only timing, unobserved remote FIFO
  paths, injected Pending states, cross-Domain denial, and heap exhaustion.
