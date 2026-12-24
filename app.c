// Runs each loop on 65,536 numbers and prints the result and the best time.
#include "loops.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 65536

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}

int main(void) {
  uint32_t *src = malloc(N * sizeof *src), *p = malloc(N * sizeof *p);
  uint32_t r = 12345;
  for (size_t i = 0; i < N; i++) {
    r = r * 1664525u + 1013904223u;
    src[i] = (r >> 4) % N;
  }
  const char *names[] = {"sum", "hop", "sort"};
  for (int which = 0; which < 3; which++) {
    double best = 1e18;
    uint64_t result = 0;
    for (int run = 0; run < 50; run++) {
      memcpy(p, src, N * sizeof *p);
      double t = now();
      result = which == 0 ? sum(p, N) : which == 1 ? hop(p, N) : sort(p, N);
      t = now() - t;
      if (t < best) best = t;
    }
    printf("%-4s result %-12lu %10.1f us\n", names[which], (unsigned long)result, best);
  }
}
