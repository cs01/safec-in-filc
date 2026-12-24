#!/bin/bash
# Builds the Safe C loops for ARM Linux and checks that Safe C refuses the two bad borrows. $1: the Safe C clang.
cd "$(dirname "$0")" || exit 1
T="--target=aarch64-linux-gnu -O2 -ffreestanding -c"; fail=0
"$1" -fsafe-c $T loops.c -o loops.o || fail=1
"$1" -fsafe-c $T tests/watch.c -o tests/watch.o || fail=1
for want in bad_keep:SC0046 bad_free:SC0005; do
  f=${want%%:*}; code=${want##*:}
  if "$1" -fsafe-c ${SDKROOT:+-isysroot "$SDKROOT"} -fsyntax-only tests/$f.c 2>&1 | grep -q "error:.*$code"; then echo "$f: refused by Safe C, $code"; else echo "$f: NOT REFUSED with $code"; fail=1; fi
done
exit $fail
