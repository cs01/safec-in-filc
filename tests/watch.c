// Reads the buffer over and over, to see if another thread's free can take it away during the call.
#include <safec.h>
#include <stddef.h>
#include <stdint.h>
uint64_t watch(const uint8_t *__counted_by(n) p, size_t n, uint64_t rounds) {
  uint64_t changed = 0;
  for (uint64_t r = 0; r < rounds; r++)
    for (size_t i = 0; i < n; i++) {
      changed += p[i] != 'x';
      __asm__ volatile("" ::: "memory");
    }
  return changed;
}
