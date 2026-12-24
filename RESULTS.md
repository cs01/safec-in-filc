# Results

One bug, three builds:

```
$ why/build.sh path/to/safe-c/clang && why/run.sh path/to/filc-0.687
== Fil-C builds count()
balance before: 100
filc safety error: cannot write pointer with ptr >= upper.
stopped (exit 133)
== plain C count(), called from Fil-C
balance before: 100
balance after:  101
NOT STOPPED (exit 0)
== Safe C count(), called from Fil-C
balance before: 100
stopped (exit 133)
== asking for Safe C's marker, count_plain.o: refused by the linker
== asking for Safe C's marker, count_safec.o: links
```

ARM Linux container, Fil-C 0.687 as released.

Before, on `main`:
```
$ ./run.sh /filc
sum  result 2149208064         47.2 us
hop  result 2147680123        114.3 us
sort result 0               14293.8 us
```
After, with the same results:
```
$ ./build.sh path/to/safe-c/clang
bad_keep: refused by Safe C, SC0046
bad_free: refused by Safe C, SC0005
$ ./run.sh /filc
sum  result 2149208064          6.5 us
hop  result 2147680123         73.9 us
sort result 0                9610.3 us
```
Wrong calls, and a buffer freed by another thread during the call. The control hides the pointer from Fil-C, to show that the test notices reused memory:
```
$ tests/run.sh /filc
count_too_big: stopped. filc safety error: 68 bytes are not in bounds of ...
middle: stopped. filc safety error: 36 bytes are not in bounds of ...
huge_count: stopped.
freed: stopped. filc safety error: 64 bytes are not in bounds of ..., free.
made_up_address: stopped. filc safety error: 4 bytes are not in bounds of 0x1000,<null>.
bad_index_inside: stopped.
race: 1250609 objects made during the call, 0 bytes changed
race_fast: 904416 objects made during the call, 0 bytes changed
control: 1260710 objects made during the call, 20391742005 bytes changed
```

JSON, crypto and the loops, best of 6 alternating rounds. The parser also reads 3,000 changed documents:
```
$ more/run.sh /filc twitter.json
           output         C us   Fil-C us    both us    Fil-C     both
json       same         1304.0     2975.1     1325.8      44%      98%
sha256     same         1634.8     3049.3     1717.8      54%      95%
chacha20   same          675.9     1898.2      775.5      36%      87%
sum        same            3.1       45.1        3.9       7%      79%
hop        same           66.5      107.2       69.1      62%      96%
sort       same         6359.8    13889.7     9484.6      46%      67%
corrupted JSON, c: 870 parsed, 2130 refused, 7a61b0be46854791
corrupted JSON, filc: 870 parsed, 2130 refused, 7a61b0be46854791
corrupted JSON, safec: 870 parsed, 2130 refused, 7a61b0be46854791
```

zstd:
```
$ zstd/run.sh /filc files/*.zst
count_too_big: stopped. filc safety error: 1041 bytes are not in bounds of ...
file                     output          C     Fil-C   Fil-C + Safe C
datagen-20M-P50.19.zst   same       1981.5    1147.0           1699.1
datagen-20M-P50.3.zst    same       2169.6    1158.7           1752.3
dict.tar.19.zst          same        937.9     454.0            740.1
dict.tar.3.zst           same       1057.6     531.6            796.9
readme.md.19.zst         same       1085.6     452.6            728.1
readme.md.3.zst          same       1021.1     461.8            702.2
zsh.bin.19.zst           same       1092.5     519.4            839.2
zsh.bin.3.zst            same       1406.6     766.1           1183.6
zstd-lib.tar.19.zst      same       2466.2    1186.9           1905.0
zstd-lib.tar.3.zst       same       2255.1    1043.5           1755.9
all                                 1803.6     954.4           1463.0  MB/s
corrupted input, c: 3 decoded, 3197 refused by zstd
corrupted input, filc: 3 decoded, 3197 refused by zstd
corrupted input, safec: 3 decoded, 3197 refused by zstd
```
