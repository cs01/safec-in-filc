#!/bin/bash
# Builds zstd's decoder for ARM Linux twice, as plain C (c/) and as Safe C (sc/).
# $1: the Safe C clang. $2: the Safe C port of zstd. $3: a folder with an ARM Linux system's /usr/include.
cd "$(dirname "$0")" || exit 1
F="--target=aarch64-linux-gnu --sysroot=$3 -isystem $3/usr/include/aarch64-linux-gnu -O3 -DNDEBUG -DXXH_NAMESPACE=ZSTD_
   -DDEBUGLEVEL=0 -DZSTD_LEGACY_SUPPORT=0 -DZSTD_TRACE=0 -fno-strict-aliasing -I$2/lib -I$2/lib/common"
fail=0
for m in c sc; do
  mkdir -p $m; X=""; [ $m = sc ] && X="-fsafe-c -mllvm -safe-c-ownership=false"; pids=()
  for f in "$2"/lib/common/*.c "$2"/lib/decompress/*.c entry.c; do "$1" $X $F -w -c "$f" -o $m/"$(basename "$f" .c)".o & pids+=($!); done
  for p in "${pids[@]}"; do wait "$p" || fail=1; done
done
rm -rf lib; cp -R "$2/lib" lib || fail=1   # the Fil-C build compiles the same source
exit $fail
