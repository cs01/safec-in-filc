#!/bin/bash
# Builds and runs the program on Linux. $1: the unpacked Fil-C release, after its setup.sh. Run build.sh first.
cd "$(dirname "$0")" || exit 1
O=$(mktemp -d)
"$1/build/bin/filcc" -O2 -yolo-assembler app.c loops.o -o "$O/app" && "$O/app"
