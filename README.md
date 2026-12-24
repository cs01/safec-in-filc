# Safe C functions inside a Fil-C program

A small [Fil-C](https://fil-c.org) program whose hot loops are built by [Safe C](https://github.com/safe-c-project/safe-c). They run at close to plain C speed and stay memory safe. Neither compiler was changed.

Fil-C can already call code it didn't compile, with `zunsafe_call`. It trusts that code completely, and it's meant for assembly kernels. Safe C checks the things Fil-C has to trust.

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

## Who checks what

| | Checked by |
|---|---|
| `p` has `n` elements and isn't freed | Fil-C, once at the call |
| the function stays inside those `n` elements | Apple's `-fbounds-safety`, which Safe C is built on |
| the function doesn't keep or free `p` | Safe C, when it compiles |
| the function has no unsafe casts or uninitialized pointers | Safe C, when it compiles |
| the memory isn't reused during the call | Fil-C's garbage collector (tested, see the first question) |

Code inside Safe C's `__unsafe` is trusted. These loops have none.

## Limits

- **Only buffers without pointers in them.** Fil-C keeps the bounds of a stored pointer in separate memory, and Safe C doesn't update it.
- **The wrapper is trusted.** `loops.h` is written by hand, and a mistake in it is a hole. A compiler could write it from `__counted_by(n)`.
- **Another thread must not write the buffer during the call.** Safe C assumes that for a borrowed buffer, and Fil-C doesn't check it.
- **Fil-C describes this kind of call as barely working.** This is a demo.

## Open questions

1. When another thread frees the buffer during the call, the memory stayed intact in our test. Does Fil-C guarantee that for pointers passed to `zunsafe_call`?
2. Could Fil-C write the wrapper, given an attribute on the declaration and `__counted_by(n)`?
3. What would work for buffers that hold pointers: handles that only Fil-C can open, or a Safe C mode that follows Fil-C's memory layout?

## Run it

```
./build.sh path/to/safe-c/clang      # Mac or Linux
./run.sh path/to/filc-0.687          # ARM Linux, after Fil-C's setup.sh
tests/run.sh path/to/filc-0.687
```
