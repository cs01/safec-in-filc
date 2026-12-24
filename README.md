# Calling Safe C from Fil-C

[Fil-C](https://fil-c.org) has an escape hatch, `zunsafe_call`, for calling code it didn't compile. It trusts that code completely, and it's meant for assembly kernels. This repo shows a way to use it and stay memory safe: build the code on the other side with [Safe C](https://github.com/safe-c-project/safe-c). Neither compiler was changed.

1. **Fil-C checks the buffer at the call:** it is real, big enough and not freed.
2. **Safe C checks the code inside:** it stays inside the buffer, and doesn't keep or free it.
3. **The linker checks that Safe C built it**, if you [ask it to](#who-checks-what).

It works for any function that takes plain buffers. The examples are hot loops, a JSON parser, crypto and a zstd decoder, because that is where Fil-C's checks cost the most.

```c
// loops.c, built by Safe C
uint64_t sum(const uint32_t *__counted_by(n) p, size_t n);

// loops.h, built by Fil-C
static inline uint64_t sum(const uint32_t *p, size_t n) {
  if (n > SIZE_MAX / sizeof *p) abort();
  zcheck((void *)p, n * sizeof *p);                       // p has n elements and isn't freed
  return zunsafe_buf_call(n * sizeof *p, "sum", p, n);
}
```

**Speed, with plain C as 100%:**

| | Plain C | Fil-C | Fil-C + Safe C |
|---|---|---|---|
| JSON parser ([jsmn](https://github.com/zserge/jsmn)) | 100% | 44% | **98%** |
| follow indexes in the data | 100% | 62% | **96%** |
| SHA-256 | 100% | 54% | **95%** |
| ChaCha20 | 100% | 36% | **87%** |
| zstd decoder (not fully checked, see [`zstd/`](zstd)) | 100% | 53% | **81%** |
| sum | 100% | 7% | **79%** |
| sort | 100% | 46% | **67%** |

All three builds give the same output. Except for zstd, everything passes all of Safe C's checks and has no `__unsafe`. Plain C and Safe C use clang 24 and Fil-C its own clang 20, so part of its gap may come from the compiler.

The JSON parser and the crypto are in [`more/`](more). [`HOT-LOOP.md`](HOT-LOOP.md) shows the assembly of `sum` before and after, and [`RESULTS.md`](RESULTS.md) has the full output of every test.

## Why not call plain C?

You can: `zunsafe_call` runs any C code, and that is the fastest option. But Fil-C can't see inside the call, so a bug there can corrupt the rest of the program. Safe C keeps the checks inside the call.

`why/` has one function with one bug, built three ways. It counts numbers and trusts that each one is below `n`:

```c
void count(uint32_t *__counted_by(n) counts, size_t n, const uint32_t *__counted_by(len) data, size_t len) {
  for (size_t i = 0; i < len; i++) counts[data[i]]++;
}
```

The input has a number that is too large, and the write lands in `balance`, an object that `count` was never given:

| `count` is built by | What happens | `balance` |
|---|---|---|
| Fil-C | stopped at the bad write | still 100 |
| plain C, called from Fil-C | **keeps running, exit code 0** | **changed to 101** |
| Safe C, called from Fil-C | stopped at the bad write | still 100 |

Fil-C's check at the call passes in both of the last two rows, because the buffers themselves are fine. The bad index is inside the data.

## What the annotations mean

An annotation on a parameter tells Safe C how much memory the pointer refers to. The same words tell the caller what Fil-C has to check before the call:

| Parameter | It points to | Fil-C checks before the call |
|---|---|---|
| `T *__counted_by(n) p` | `n` elements | `n * sizeof(T)` bytes |
| `T *_Nullable __counted_by_or_null(n) p` | `n` elements, or it is null | the same, unless `p` is null |
| `void *__sized_by(n) p` | `n` bytes | `n` bytes |
| `T *__ended_by(end) p` | everything from `p` up to `end` | the bytes between them, in one object |
| `T *p` | one `T` | `sizeof(T)` bytes |

This repo uses the two `__counted_by` forms. The others work in Safe C but haven't been tried with Fil-C here.

- **The call doesn't change.** An annotated parameter is still an ordinary 8-byte pointer, so Fil-C can pass it like any other C argument.
- **Inside the function, a local copy of the pointer is wide.** It holds the address and both bounds, so `q = p + 4` can still be checked. The optimizer drops the parts it doesn't need.
- **Other compilers ignore them.** A `#define` turns the annotations into nothing.

More: [Safe C's bounds guide](https://safe-c-project.github.io/docs/bounds/) and [Clang's `-fbounds-safety`](https://clang.llvm.org/docs/BoundsSafety/BoundsSafety.html), where they come from.

## Who checks what

Fil-C doesn't know that `sum` is safe. `zunsafe_buf_call(size, "sum", ...)` jumps to whatever code the linker finds under that name. The safety comes from these checks:

| | Checked by |
|---|---|
| `p` has `n` elements and isn't freed | Fil-C, once at the call |
| the function stays inside those `n` elements | Apple's `-fbounds-safety`, which Safe C is built on |
| the function doesn't keep or free `p` | Safe C, when it compiles |
| the function has no unsafe casts or uninitialized pointers | Safe C, when it compiles |
| the memory isn't reused during the call | Fil-C's garbage collector (tested, see the first question) |
| the linked function is the one Safe C built | the linker, **if you ask it to** (see below) |
| the wrapper checks the right size | **nobody**: it is written by hand |

Code inside Safe C's `__unsafe` is trusted. These loops have none.

**Asking the linker.** Safe C leaves a symbol next to every function it builds. Its name has a hash of the function's type, annotations included. Requiring that symbol makes the link fail if `count` was built by something else, or with other annotations:

```
filcc main.c count.o -Wl,--require-defined=__safec_type_differs_or_defined_without_safe_c.count.50C05D9A6967CEB
```

`why/run.sh` shows it: the plain C `count` is refused and the Safe C one links. It catches mistakes, not someone who adds the symbol to other code on purpose. Only `why/run.sh` uses it so far.

## Limits

- **Only buffers without pointers in them.** Fil-C keeps the bounds of a stored pointer in separate memory, and Safe C doesn't update it.
- **The wrapper is trusted.** `loops.h` is written by hand, and a mistake in it is a hole. A compiler could write it from `__counted_by(n)`.
- **Another thread must not write the buffer during the call.** Safe C assumes that for a borrowed buffer, and Fil-C doesn't check it.
- **Fil-C describes this kind of call as barely working.** This is a demo.

## Open questions

1. When another thread frees the buffer during the call, the memory stayed intact in our test. Does Fil-C guarantee that for pointers passed to `zunsafe_call`?
2. Could Fil-C write the wrapper? See the suggestion below.
3. What would work for buffers that hold pointers: handles that only Fil-C can open, or a Safe C mode that follows Fil-C's memory layout?

## Suggestion: let Fil-C write the wrapper

`__counted_by(n)` already says what has to be checked. If Fil-C could read it, `loops.h` would be one ordinary declaration:

```c
__attribute__((safe_c)) uint64_t sum(const uint32_t *__counted_by(n) p, size_t n);
```

A call would check that `p` has `n` elements (and is writable, unless it's `const`), then call `sum` directly. Nobody could forget the check or get it wrong. Fil-C should refuse the declaration if it can't check it: a pointer with no count, or a buffer that holds pointers.

If it also required Safe C's symbol for `sum`, it would refuse a `sum` that Safe C didn't build. Then neither the check nor the linked code would have to be trusted to be the right one.

## Run it

```
./build.sh path/to/safe-c/clang      # Mac or Linux
./run.sh path/to/filc-0.687          # ARM Linux, after Fil-C's setup.sh
tests/run.sh path/to/filc-0.687

why/build.sh path/to/safe-c/clang
why/run.sh path/to/filc-0.687

more/build.sh path/to/safe-c/clang path/to/linux-sysroot
more/run.sh path/to/filc-0.687 file.json
```
