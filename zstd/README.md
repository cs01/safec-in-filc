# zstd's decoder in Safe C, called from Fil-C

A Fil-C program that decodes files with [zstd](https://github.com/facebook/zstd) 1.6.0. The whole decoder is built by Safe C and called through one function, `zs_decompress` in `entry.c`. Fil-C checks three byte buffers at that call: input, output and a work area.

zstd's own structs are full of pointers. They live in the work area, which only the decoder reads, so Fil-C never needs to know about them.

| Decoding, 10 files | MB/s | Compared with C |
|---|---|---|
| Plain C | 1804 | |
| All Fil-C | 954 | 1.9x slower |
| Fil-C with the Safe C decoder | 1463 | 1.2x slower |

All three builds use the same source and give the same output. They also agree on 3,200 corrupted inputs. Plain C and Safe C are built by clang 24, Fil-C by its own clang 20, so part of the difference may come from the compilers.

## What isn't proven yet

- **That the decoder only borrows the buffers.** Safe C's ownership checks are off for this port (`-safe-c-ownership=false`); 232 errors are left to fix. `zs_decompress` starts from a fresh state on each call, so old pointers shouldn't be used again, but no compiler checks that.
- **The fastest copy and Huffman loops.** They are marked `__unsafe` and were checked by hand.

Bounds, null and cast checks are on everywhere else.

## Run it

```
zstd/build.sh path/to/safe-c/clang path/to/zstd-port path/to/linux-sysroot
zstd/run.sh path/to/filc-0.687 files/*.zst      # ARM Linux
```

The Safe C port of zstd isn't published yet.
