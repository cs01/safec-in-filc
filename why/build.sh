#!/bin/bash
# Builds count.c twice for ARM Linux, as plain C and as Safe C. $1: the Safe C clang.
cd "$(dirname "$0")" || exit 1
T="--target=aarch64-linux-gnu -O2 -ffreestanding -c"
"$1" $T count.c -o count_plain.o && "$1" -fsafe-c $T count.c -o count_safec.o
