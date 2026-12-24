#!/bin/bash
# Builds each program for ARM Linux twice, as plain C (c/) and as Safe C with every check on (sc/).
# $1: the Safe C clang. $2: a folder with an ARM Linux system's /usr/include.
cd "$(dirname "$0")" || exit 1
fail=0
for m in c sc; do
  mkdir -p $m; X=""; [ $m = sc ] && X=-fsafe-c
  for f in sha256.c chacha20.c json.c ../loops.c; do
    "$1" $X --target=aarch64-linux-gnu --sysroot="$2" -isystem "$2/usr/include/aarch64-linux-gnu" -O3 -c $f -o $m/"$(basename $f .c)".o || fail=1
  done
done
grep -n '__unsafe' *.c *.h ../loops.c && fail=1   # none of this code may opt out of the checks
exit $fail
