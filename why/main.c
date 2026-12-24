// Calls count() with a number that is too large. It lands in 'balance', an object count() was never given.
#include <stdfil.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef ALL_FILC
#include "count.c"
#else
#include <stddef.h>
#include <stdint.h>
static void count(uint32_t *counts, size_t n, const uint32_t *data, size_t len) {
  zcheck(counts, n * sizeof *counts);
  zcheck_readonly(data, len * sizeof *data);
  zunsafe_call("count", counts, n, data, len);
}
#endif

int main(void) {
  uint32_t *counts = calloc(16, 4), *balance = calloc(16, 4);
  if (balance < counts) { uint32_t *t = counts; counts = balance; balance = t; }
  balance[0] = 100;
  // The test works out the distance so that the bad write hits the same object every time.
  uint32_t data[] = {1, 2, 2, (uint32_t)(((uintptr_t)balance - (uintptr_t)counts) / 4)};
  printf("balance before: %u\n", balance[0]);
  fflush(stdout);
  count(counts, 16, data, 4);
  printf("balance after:  %u\n", balance[0]);
  return 0;
}
