#!/bin/bash
# Compares the three builds on ARM Linux. $1: the unpacked Fil-C release. $2: a JSON file.
cd "$(dirname "$0")" || exit 1
FILCC=$1/build/bin/filcc; O=$(mktemp -d); fail=0
gcc -O3 bench.c c/*.o -o "$O/c" && "$FILCC" -O3 bench.c sha256.c chacha20.c json.c ../loops.c -o "$O/filc" &&
  "$FILCC" -O3 -yolo-assembler -DCALL_SAFE_C bench.c sc/*.o -o "$O/safec" || exit 1
# The builds take turns, and the best time of each counts, so that a busy moment doesn't hit only one of them
for round in 1 2 3 4 5 6; do for b in c filc safec; do "$O/$b" "$2" >> "$O/$b.all" || fail=1; done; done
for b in c filc safec; do awk '!($1 in t){t[$1]=$3;h[$1]=$2;n[++k]=$1} h[$1]!=$2{h[$1]="unstable-" FILENAME} $3<t[$1]{t[$1]=$3} END{for(i=1;i<=k;i++)print n[i],h[n[i]],t[n[i]]}' "$O/$b.all" > "$O/$b.txt"; done
printf '%-10s %-8s %10s %10s %10s %8s %8s\n' "" output "C us" "Fil-C us" "both us" Fil-C both
paste "$O"/{c,filc,safec}.txt | awk '{s=($2==$5&&$5==$8);if(!s)bad=1;printf "%-10s %-8s %10s %10s %10s %7.0f%% %7.0f%%\n",$1,s?"same":"DIFFERS",$3,$6,$9,100*$3/$6,100*$3/$9}END{exit bad}' || fail=1
for b in c filc safec; do "$O/$b" "$2" fuzz > "$O/$b.fuzz" 2>&1 & done; wait
for b in c filc safec; do echo "corrupted JSON, $b: $(tail -1 "$O/$b.fuzz")"; cmp -s "$O/c.fuzz" "$O/$b.fuzz" || fail=1; done
exit $fail
