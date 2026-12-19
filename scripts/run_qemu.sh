#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
set -eu
: "${QEMU:=qemu-system-riscv64}"
: "${FIRMWARE:=build-rf/platform/generic/firmware/fw_payload.bin}"
: "${HARTS:=1}"
: "${MEMORY:=128M}"
: "${TIMEOUT_SEC:=12}"
timeout "${TIMEOUT_SEC}s" "$QEMU" -machine virt -nographic -m "$MEMORY" \
	-smp "$HARTS" -bios "$FIRMWARE" -no-reboot
