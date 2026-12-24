// Three loops over a buffer of numbers. Built by Safe C and called from Fil-C.
#ifdef __SAFE_C__
#include <safec.h>
#else
#define __counted_by(n)
#endif
#include <stddef.h>
#include <stdint.h>

uint64_t sum(const uint32_t *__counted_by(n) p, size_t n) {
  uint64_t s = 0;
  for (size_t i = 0; i < n; i++) s += p[i];
  return s;
}

// Each index comes from the data.
uint64_t hop(const uint32_t *__counted_by(n) p, size_t n) {
  uint32_t at = 0;
  uint64_t s = 0;
  for (size_t i = 0; i < n; i++) {
    at = p[at];
    s += at ^ i;
  }
  return s;
}

uint64_t sort(uint32_t *__counted_by(n) p, size_t n) {
  for (size_t gap = n / 2; gap > 0; gap /= 2)
    for (size_t i = gap; i < n; i++) {
      uint32_t v = p[i];
      size_t j = i;
      for (; j >= gap && p[j - gap] > v; j -= gap) p[j] = p[j - gap];
      p[j] = v;
    }
  return n ? p[0] : 0;
}
