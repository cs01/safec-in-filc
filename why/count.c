// Counts how often each number occurs. The bug: a number of n or more isn't checked.
#ifdef __SAFE_C__
#include <ptrcheck.h>
#else
#define __counted_by(n)
#endif
#include <stddef.h>
#include <stdint.h>

void count(uint32_t *__counted_by(n) counts, size_t n, const uint32_t *__counted_by(len) data, size_t len) {
  for (size_t i = 0; i < len; i++) counts[data[i]]++;
}
