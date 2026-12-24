#!/bin/bash
# Checks that wrong calls are stopped. $1: the unpacked Fil-C release.
cd "$(dirname "$0")" || exit 1
O=$(mktemp -d); A=$O/attacks; fail=0
"$1/build/bin/filcc" -O2 -yolo-assembler attacks.c ../loops.o watch.o -o "$A" || exit 1
for t in count_too_big middle huge_count freed made_up_address bad_index_inside; do
  { "$A" $t > "$O/$t"; rc=$?; } 2> "$O/err"
  # 128 and up: killed by a signal, which is how both compilers stop a program
  if [ $rc -ge 128 ]; then echo "$t: stopped. $(cat "$O/$t" "$O/err" | grep -m1 -o 'filc safety error: .*')"; else echo "$t: NOT STOPPED ($rc)"; fail=1; fi
done
for t in race race_fast control; do "$A" $t > "$O/$t" 2>&1 & done; wait
for t in race race_fast control; do echo "$t: $(tail -1 "$O/$t")"; done
grep -q ' 0 bytes changed' "$O/race" && grep -q ' 0 bytes changed' "$O/race_fast" || fail=1
grep -q ' 0 bytes changed' "$O/control" && { echo "the control saw no change, so the race tests prove little"; fail=1; }
exit $fail
