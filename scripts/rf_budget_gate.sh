#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
set -eu
: "${ELF:=build-rf/platform/generic/firmware/fw_payload.elf}"
: "${TEXT_MAX:=1048576}"
: "${DATA_MAX:=262144}"
: "${BSS_MAX:=262144}"

[ -f "$ELF" ] || { echo "missing ELF: $ELF" >&2; exit 2; }
read_section() {
	riscv64-linux-gnu-size -A "$ELF" | awk -v n="$1" '$1 == n { print $2; found=1 } END { if (!found) print 0 }' | tail -1
}
text_size=$(read_section .text)
data_size=$(read_section .data)
bss_size=$(read_section .bss)
printf '{"elf":"%s","text":%s,"data":%s,"bss":%s}\n' "$ELF" "$text_size" "$data_size" "$bss_size"
[ "$text_size" -le "$TEXT_MAX" ]
[ "$data_size" -le "$DATA_MAX" ]
[ "$bss_size" -le "$BSS_MAX" ]
