/* SPDX-License-Identifier: BSD-2-Clause */
#include <sbi/riscv_atomic.h>
#include <sbi/riscv_asm.h>
#include <sbi/riscv_barrier.h>
#include <sbi/sbi_console.h>
#include <sbi/sbi_ecall_interface.h>
#include <sbi/sbi_rf.h>
#include <sbi/sbi_string.h>

#ifdef CONFIG_SBI_RF
struct rf_slot { ulong ext, fid, calls, errors, total; ulong hist[SBI_RF_HIST_BUCKETS]; };
static struct rf_slot slots[SBI_RF_MAX_ECALL_SLOTS];
static atomic_t rf_lock = ATOMIC_INITIALIZER(0);
static ulong boot_events[2][6];
static ulong events[SBI_RF_EVENT_SLOTS];
static ulong ecall_seen, ecall_sampled;
static ulong failures[6];
static inline ulong rf_now(void) { return csr_read(CSR_TIME); }
static struct rf_slot *rf_slot(ulong ext, ulong fid)
{
	ulong i, free = SBI_RF_MAX_ECALL_SLOTS;
	for (i = 0; i < SBI_RF_MAX_ECALL_SLOTS; i++) {
		if (slots[i].calls && slots[i].ext == ext && slots[i].fid == fid) return &slots[i];
		if (!slots[i].calls && free == SBI_RF_MAX_ECALL_SLOTS) free = i;
	}
	return free == SBI_RF_MAX_ECALL_SLOTS ? NULL : &slots[free];
}
void sbi_rf_init(bool cold_boot) { if (cold_boot) { sbi_memset(slots, 0, sizeof(slots)); sbi_memset(boot_events, 0, sizeof(boot_events)); sbi_memset(events, 0, sizeof(events)); sbi_memset(failures, 0, sizeof(failures)); ecall_seen = ecall_sampled = 0; } }
void sbi_rf_failure(u32 phase, long error) { if (phase < 6 && error && failures[phase] != ~0UL) failures[phase]++; }
void sbi_rf_event(u32 event, ulong value) { if (event < SBI_RF_EVENT_SLOTS && events[event] != ~0UL) events[event]++; }
void sbi_rf_boot_event(u32 phase, bool begin) { if (phase < 6) boot_events[begin ? 0 : 1][phase] = rf_now(); }
void sbi_rf_ecall_begin(ulong ext, ulong fid, ulong *token)
{
	ulong n = ++ecall_seen;
	(void)n;
#if CONFIG_SBI_RF_SAMPLE_MODE == 0
	*token = rf_now();
#elif CONFIG_SBI_RF_SAMPLE_MODE == 1
	*token = (n % CONFIG_SBI_RF_SAMPLE_PERIOD) ? 0 : rf_now();
#else
	/* Bounded adaptive policy: sample more frequently while the table is sparse. */
	ulong period = (ecall_sampled < SBI_RF_MAX_ECALL_SLOTS) ? 1 : CONFIG_SBI_RF_SAMPLE_PERIOD;
	*token = (n % period) ? 0 : rf_now();
#endif
	if (*token) ecall_sampled++;
}
void sbi_rf_ecall_end(ulong ext, ulong fid, ulong token, long error)
{
	struct rf_slot *s; ulong d = rf_now() - token, b = 0;
	if (!token) return;
	/* ECALL-level logical request classes remain observable even when the
	 * optional lower-level device callback is not present on a platform. */
	if (ext == SBI_EXT_IPI) events[10]++;
	else if (ext == SBI_EXT_RFENCE) events[11]++;
	else if (ext == SBI_EXT_HSM) events[12]++;
	else if (ext == 0xdead) events[13]++;
	while (b + 1 < SBI_RF_HIST_BUCKETS && d >= (1UL << (b + 3))) b++;
	while (atomic_xchg(&rf_lock, 1)) cpu_relax();
	s = rf_slot(ext, fid);
	if (s) { s->ext = ext; s->fid = fid; s->calls++; s->total += d; if (error) s->errors++; s->hist[b]++; }
	atomic_write(&rf_lock, 0);
}
void sbi_rf_dump(void)
{
	ulong i, start, end;
	sbi_printf("RF: boot phases captured with CSR_TIME; ecall slots=%d\n", SBI_RF_MAX_ECALL_SLOTS);
	for (i = 0; i < 6; i++) {
		start = boot_events[0][i];
		end = boot_events[1][i];
		if (start && end && end >= start)
			sbi_printf("RF: boot_phase=%lu ticks=%lu\n", i, end - start);
	}
	for (i = 0; i < SBI_RF_MAX_ECALL_SLOTS; i++) if (slots[i].calls)
		sbi_printf("RF: ecall ext=0x%lx fid=0x%lx n=%lu err=%lu total=%lu\n", slots[i].ext, slots[i].fid, slots[i].calls, slots[i].errors, slots[i].total);
	for (i = 0; i < SBI_RF_EVENT_SLOTS; i++) if (events[i]) sbi_printf("RF: event=%lu n=%lu\n", i, events[i]);
	for (i = 0; i < 6; i++) if (failures[i]) sbi_printf("RF: boot_failure_phase=%lu n=%lu\n", i, failures[i]);
}
#else
void sbi_rf_init(bool cold_boot) { }
void sbi_rf_boot_event(u32 phase, bool begin) { }
void sbi_rf_ecall_begin(ulong ext, ulong fid, ulong *token) { *token = 0; }
void sbi_rf_ecall_end(ulong ext, ulong fid, ulong token, long error) { }
void sbi_rf_dump(void) { }
void sbi_rf_event(u32 event, ulong value) { }
void sbi_rf_failure(u32 phase, long error) { }
#endif
