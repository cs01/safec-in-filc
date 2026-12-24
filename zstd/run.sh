#!/bin/bash
# Compares three builds of zstd's decoder on ARM Linux. $1: the unpacked Fil-C release. $2...: .zst files.
cd "$(dirname "$0")" || exit 1
FILCC=$1/build/bin/filcc; shift; O=$(mktemp -d); mkdir "$O/fil"; fail=0
D="-DNDEBUG -DXXH_NAMESPACE=ZSTD_ -DDEBUGLEVEL=0 -DZSTD_LEGACY_SUPPORT=0 -DZSTD_TRACE=0 -Ilib -Ilib/common"
for f in lib/common/*.c lib/decompress/*.c entry.c; do "$FILCC" -O3 $D -w -c $f -o "$O/fil/$(basename $f .c).o" & done; wait
gcc -O3 bench.c c/*.o -o "$O/c" && "$FILCC" -O3 bench.c "$O"/fil/*.o -o "$O/filc" &&
  "$FILCC" -O3 -yolo-assembler -DCALL_SAFE_C bench.c sc/*.o -o "$O/safec" || exit 1
{ "$O/safec" count_too_big > "$O/bad" 2>&1; rc=$?; } 2>/dev/null
if [ $rc -ge 128 ]; then echo "count_too_big: stopped. $(grep -m1 -o 'filc safety error: .*' "$O/bad")"; else echo "count_too_big: NOT STOPPED"; fail=1; fi
for b in c filc safec; do "$O/$b" bench "$@" > "$O/$b.txt" || fail=1; done
printf '%-24s %-7s %9s %9s %16s\n' file output C Fil-C "Fil-C + Safe C"
paste "$O"/{c,filc,safec}.txt | awk '$1=="all"{printf "%-24s %-7s %9s %9s %16s  MB/s\n","all","",$2,$5,$8;next}{s=($2==$6&&$6==$10);if(!s)bad=1;printf "%-24s %-7s %9s %9s %16s\n",$1,s?"same":"DIFFERS",$3,$7,$11}END{exit bad}' || fail=1
for b in c filc safec; do "$O/$b" 400 "$@" > "$O/$b.fuzz" 2>&1 & done; wait
for b in c filc safec; do echo "corrupted input, $b: $(tail -1 "$O/$b.fuzz")"; cmp -s "$O/c.fuzz" "$O/$b.fuzz" || fail=1; done
exit $fail
