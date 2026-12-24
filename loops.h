// Calls the Safe C loops from Fil-C. Fil-C checks here that p has n elements and isn't freed. Safe C has checked that
// the loops stay inside those n elements and only borrow p. Written by hand; a compiler could write it from
// '__counted_by(n)'.
#include <stddef.h>
#include <stdfil.h>
#include <stdint.h>
#include <stdlib.h>
#define SAFE_C_LOOP(name, type)                              \
  static inline uint64_t name(type *p, size_t n) {           \
    if (n > SIZE_MAX / sizeof *p) abort();                   \
    zcheck((void *)p, n * sizeof *p);                        \
    return zunsafe_buf_call(n * sizeof *p, #name, p, n);     \
  }
SAFE_C_LOOP(sum, const uint32_t)
SAFE_C_LOOP(hop, const uint32_t)
SAFE_C_LOOP(sort, uint32_t)
