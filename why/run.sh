#!/bin/bash
# Runs the same bug built three ways. Only plain C may miss it. $1: the unpacked Fil-C release. Run build.sh first.
cd "$(dirname "$0")" || exit 1
O=$(mktemp -d); F="$1/build/bin/filcc -O2 -yolo-assembler"; fail=0
$F -DALL_FILC main.c -o "$O/filc" && $F main.c count_plain.o -o "$O/plain" && $F main.c count_safec.o -o "$O/safec" || exit 1
for v in filc plain safec; do
  case $v in filc) echo "== Fil-C builds count()";; plain) echo "== plain C count(), called from Fil-C";; safec) echo "== Safe C count(), called from Fil-C";; esac
  { "$O/$v"; rc=$?; } > "$O/out" 2> "$O/err"
  cat "$O/out"; grep -m1 -o 'filc safety error: .*' "$O/err"
  if [ $rc -ge 128 ]; then echo "stopped (exit $rc)"; else echo "NOT STOPPED (exit $rc)"; fi
  if [ $v = plain ]; then [ $rc = 0 ] && grep -q 'after:  101' "$O/out" || fail=1; else [ $rc -ge 128 ] || fail=1; fi
done
# Safe C leaves this symbol next to count(). The number is a hash of count()'s type, annotations included. Asking the
# linker for it refuses a count() that something else built, or that was built with other annotations.
M=__safec_type_differs_or_defined_without_safe_c.count.50C05D9A6967CEB
for v in plain safec; do
  if $F main.c count_$v.o -Wl,--require-defined=$M -o "$O/marked" 2> "$O/err"; then r=links; else r="refused by the linker"; grep -q "$M" "$O/err" || r="failed for another reason"; fi
  echo "== asking for Safe C's marker, count_$v.o: $r"
  case $v:$r in plain:refused*|safec:links) ;; *) cat "$O/err"; fail=1;; esac
done
exit $fail
