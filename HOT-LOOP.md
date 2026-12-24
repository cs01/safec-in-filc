# The hot loop, before and after

**Before: Fil-C builds the loop**, and checks every read.
```c
uint64_t sum(const uint32_t *p, size_t n) {
  uint64_t s = 0;
  for (size_t i = 0; i < n; i++)
    s += p[i];                    // checked every time: is p + i inside the object?
  return s;
}
```
18 instructions for each number:
```asm
.LBB1_2:
    str   x3, [sp, #24]
    cbz   x3, fail                // does p have an object?
    add   x8, x2, x21             // address of p[i]
    cmp   x8, x3
    b.lo  fail                    // before the start?
    ldur  x9, [x3, #-16]          // load the object's end from its header
    sub   x9, x9, #4
    cmp   x8, x9
    b.hi  fail                    // past the end?
    ldrb  w9, [x19, #8]           // does the garbage collector need this thread?
    ldr   w23, [x8]               // <- read p[i]
    tst   w9, #0xe
    b.ne  slow_path
    add   x22, x22, #1            // i++
    add   x1, x1, x23             // <- s += p[i]
    add   x21, x21, #4
    cmp   x22, x4
    b.lo  .LBB1_2
```

**After: Safe C builds the loop**, and Fil-C checks the buffer once, before the call.
```c
// Fil-C: runs once per call
zcheck((void *)p, n * sizeof *p);                      // are there really n numbers at p?
return zunsafe_buf_call(n * sizeof *p, "sum", p, n);

// Safe C
uint64_t sum(const uint32_t *__counted_by(n) p, size_t n) {
  uint64_t s = 0;
  for (size_t i = 0; i < n; i++)
    s += p[i];                    // i < n is always true here, so the compiler removes the check
  return s;
}
```
8 instructions for every 16 numbers. With the checks gone, the compiler can use vector instructions:
```asm
.LBB0_7:
    ldp    q4, q5, [x8, #-32]     // <- read 8 numbers
    subs   x11, x11, #16
    ldp    q6, q7, [x8], #64      // <- read 8 more
    uadalp v0.2d, v4.4s           // <- add all 16
    uadalp v1.2d, v5.4s
    uadalp v2.2d, v6.4s
    uadalp v3.2d, v7.4s
    b.ne   .LBB0_7
```

**When the check can't be removed, it stays.** In `hop`, the next index comes from the data, so Safe C compares it with `n` before each read:
```c
at = p[at];                       // nobody knows 'at' in advance
```
```asm
    cmp   x1, x10                 // at < n?
    b.ls  panic                   // no: stop the program
    ldr   w10, [x0, x10, lsl #2]  // <- read p[at]
```
This is cheaper than Fil-C's check because `n` is already in a register.

## A real parser: jsmn

jsmn reads untrusted JSON into an array of tokens. The port adds counts to its pointers and moves one parameter; the logic is unchanged:
```diff
-int jsmn_parse(jsmn_parser *parser, const char *js, const size_t len,
-               jsmntok_t *tokens, const unsigned int num_tokens);
+int jsmn_parse(jsmn_parser *parser, const char *__counted_by(len) js, const size_t len,
+               jsmntok_t *_Nullable __counted_by_or_null(num_tokens) tokens, const unsigned int num_tokens);
```
