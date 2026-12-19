#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
set -eu
: "${BUILD:=build-rf}"
: "${OUT:=benchmark}"
mkdir -p "$OUT"
printf '{"platform":"generic","build":"%s","files":[' "$BUILD" > "$OUT/resource.json"
first=1
for f in "$BUILD"/platform/generic/firmware/*.elf; do
	[ -f "$f" ] || continue
	[ "$first" -eq 1 ] || printf ',' >> "$OUT/resource.json"
	first=0
	sz=$(stat -c %s "$f")
	printf '{"file":"%s","size":%s}' "$(basename "$f")" "$sz" >> "$OUT/resource.json"
done
printf ']}\n' >> "$OUT/resource.json"
