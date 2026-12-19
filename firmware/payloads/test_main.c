/*
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2019 Western Digital Corporation or its affiliates.
 *
 * Authors:
 *   Anup Patel <anup.patel@wdc.com>
 */

#include <sbi/sbi_ecall_interface.h>
#include <sbi/sbi_string.h>

struct sbiret {
	unsigned long error;
	unsigned long value;
};

struct sbiret sbi_ecall(int ext, int fid, unsigned long arg0,
			unsigned long arg1, unsigned long arg2,
			unsigned long arg3, unsigned long arg4,
			unsigned long arg5)
{
	struct sbiret ret;

	register unsigned long a0 asm ("a0") = (unsigned long)(arg0);
	register unsigned long a1 asm ("a1") = (unsigned long)(arg1);
	register unsigned long a2 asm ("a2") = (unsigned long)(arg2);
	register unsigned long a3 asm ("a3") = (unsigned long)(arg3);
	register unsigned long a4 asm ("a4") = (unsigned long)(arg4);
	register unsigned long a5 asm ("a5") = (unsigned long)(arg5);
	register unsigned long a6 asm ("a6") = (unsigned long)(fid);
	register unsigned long a7 asm ("a7") = (unsigned long)(ext);
	asm volatile ("ecall"
		      : "+r" (a0), "+r" (a1)
		      : "r" (a2), "r" (a3), "r" (a4), "r" (a5), "r" (a6), "r" (a7)
		      : "memory");
	ret.error = a0;
	ret.value = a1;

	return ret;
}

static inline void sbi_ecall_console_puts(const char *str)
{
	sbi_ecall(SBI_EXT_DBCN, SBI_EXT_DBCN_CONSOLE_WRITE,
		  sbi_strlen(str), (unsigned long)str, 0, 0, 0, 0);
}

static inline void sbi_ecall_shutdown(void)
{
	sbi_ecall(SBI_EXT_SRST, SBI_EXT_SRST_RESET,
		  SBI_SRST_RESET_TYPE_SHUTDOWN, SBI_SRST_RESET_REASON_NONE,
		  0, 0, 0, 0);
}

#define wfi()                                             \
	do {                                              \
		__asm__ __volatile__("wfi" ::: "memory"); \
	} while (0)

void test_main(unsigned long a0, unsigned long a1)
{
	unsigned long i;
	sbi_ecall_console_puts("\nTest payload running\n");
	/* Bounded ECALL workload for RF profiler validation. */
	for (i = 0; i < 32; i++)
		sbi_ecall(SBI_EXT_BASE, SBI_EXT_BASE_GET_SPEC_VERSION,
			 0, 0, 0, 0, 0, 0);
	for (i = 0; i < 4; i++)
		sbi_ecall(0xdead, 0, 0, 0, 0, 0, 0, 0);
	/* Exercise real multi-HART delivery paths; unsupported targets return an
	 * SBI error and are intentionally retained as diagnostic evidence. */
	/* Repeated bounded pressure: every request still follows the real SBI
	 * delivery and completion path; no request is dropped by the payload. */
	for (i = 0; i < 8; i++) {
		sbi_ecall(SBI_EXT_IPI, SBI_EXT_IPI_SEND_IPI, 0xe, 0, 0, 0, 0, 0);
		sbi_ecall(SBI_EXT_RFENCE, SBI_EXT_RFENCE_REMOTE_FENCE_I,
			  0xe, 0, 0, 0, 0, 0);
	}
	sbi_ecall(SBI_EXT_HSM, SBI_EXT_HSM_HART_GET_STATUS, 0, 0, 0, 0, 0, 0);
	/* Invalid start address exercises the real Domain permission boundary. */
	sbi_ecall(SBI_EXT_HSM, SBI_EXT_HSM_HART_START, 1, ~0UL, 0, 0, 0, 0);
	/* Invalid hart ID exercises HSM target validation without changing state. */
	sbi_ecall(SBI_EXT_HSM, SBI_EXT_HSM_HART_START, 99, 0, 0, 0, 0, 0);
	/* DBCN range checks: zero length and overflowing address+length. */
	sbi_ecall(SBI_EXT_DBCN, SBI_EXT_DBCN_CONSOLE_WRITE, 0, 0, 0, 0, 0, 0);
	sbi_ecall(SBI_EXT_DBCN, SBI_EXT_DBCN_CONSOLE_WRITE, ~0UL, ~0UL, 0, 0, 0, 0);
	/* Bounded observation window for remote notification/processing. */
	for (i = 0; i < 1000000; i++)
		__asm__ volatile ("nop" ::: "memory");
	sbi_ecall_shutdown();
	sbi_ecall_console_puts("sbi_ecall_shutdown failed to execute.\n");
}
