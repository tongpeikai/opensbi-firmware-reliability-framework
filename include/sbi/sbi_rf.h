/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef __SBI_RF_H__
#define __SBI_RF_H__

#include <sbi/sbi_types.h>

#define SBI_RF_MAX_ECALL_SLOTS 32
#define SBI_RF_HIST_BUCKETS 8
#define SBI_RF_EVENT_SLOTS 26

void sbi_rf_init(bool cold_boot);
void sbi_rf_boot_event(u32 phase, bool begin);
void sbi_rf_ecall_begin(ulong extid, ulong fid, ulong *token);
void sbi_rf_ecall_end(ulong extid, ulong fid, ulong token, long error);
void sbi_rf_dump(void);
void sbi_rf_event(u32 event, ulong value);
void sbi_rf_failure(u32 phase, long error);

enum sbi_rf_boot_phase {
	SBI_RF_PHASE_ENTRY = 0,
	SBI_RF_PHASE_SCRATCH,
	SBI_RF_PHASE_HEAP,
	SBI_RF_PHASE_PLATFORM,
	SBI_RF_PHASE_ECALL,
	SBI_RF_PHASE_READY,
};

#endif
