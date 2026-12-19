#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
set -eu
: "${CROSS_COMPILE:=riscv64-linux-gnu-}"
: "${PLATFORM:=generic}"
: "${O:=build-rf}"
exec make O="$O" PLATFORM="$PLATFORM" CROSS_COMPILE="$CROSS_COMPILE" -j2 "$@"
