// Decodes files. The same program for all three builds; only 'decompress' differs.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef CALL_SAFE_C
#include <stdfil.h>
static size_t work_size(void) { return zunsafe_fast_call("zs_work_size"); }
static size_t decompress(uint8_t *work, size_t work_size, uint8_t *dst, size_t dst_size, const uint8_t *src, size_t src_size) {
  zcheck(work, work_size);
  zcheck(dst, dst_size);
  zcheck_readonly(src, src_size);
  return zunsafe_buf_call(dst_size, "zs_decompress", work, work_size, dst, dst_size, src, src_size);
}
#else
size_t zs_work_size(void);
size_t zs_decompress(uint8_t *, size_t, uint8_t *, size_t, const uint8_t *, size_t);
#define work_size zs_work_size
#define decompress zs_decompress
#endif
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static uint64_t hash(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603u; for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211u; return h; }
#define CAP (32u << 20)
int main(int argc, char **argv) {
  size_t ws = work_size();
  uint8_t *work = malloc(ws), *dst = malloc(CAP), *src = malloc(CAP);
  const char *mode = argv[1];
  if (!strcmp(mode, "count_too_big")) {  // Fil-C must stop this before zstd runs
    uint8_t *small = malloc(1024);
    decompress(work, ws, small, 1025 + 16, src, 100);
    return 0;
  }
  double total_time = 0, total_bytes = 0;
  long ok = 0, errors = 0;
  for (int a = 2; a < argc; a++) {
    FILE *f = fopen(argv[a], "rb");
    size_t n = fread(src, 1, CAP, f);
    fclose(f);
    uint8_t *exact = malloc(n);  // exactly n bytes, so reading past the input is caught
    memcpy(exact, src, n);
    if (!strcmp(mode, "bench")) {
      size_t out = decompress(work, ws, dst, CAP, exact, n);
      if (out > CAP) { printf("%s failed\n", argv[a]); return 1; }
      uint8_t *d = malloc(out);
      int rounds = (int)(60000000 / (out + 1)) + 1;
      double best = 1e9;
      for (int run = 0; run < 12; run++) {
        double t = now();
        for (int k = 0; k < rounds; k++) if (decompress(work, ws, d, out, exact, n) != out) return 1;
        t = (now() - t) / rounds;
        if (t < best) best = t;
      }
      const char *base = strrchr(argv[a], '/');
      printf("%-24s %016llx %9.1f MB/s\n", base ? base + 1 : argv[a], (unsigned long long)hash(d, out), out / best / 1e6);
      total_time += best; total_bytes += out;
    } else if (n < 2000000) {  // fuzz: change a few bytes, decode, and hash whatever comes out
      uint32_t r = 1;
      for (int k = 0; k < atoi(mode); k++) {
        memcpy(exact, src, n);
        for (int j = 0; j < 1 + k % 4; j++) { r = r * 1664525u + 1013904223u; size_t at = (r >> 3) % n; r = r * 1664525u + 1013904223u; exact[at] = r >> 13; }
        size_t out = decompress(work, ws, dst, CAP, exact, k % 3 ? n : n - n / 7);
        if (out > CAP) errors++; else ok++;
      }
    }
  }
  if (!strcmp(mode, "bench")) printf("%-24s %16s %9.1f MB/s\n", "all", "", total_bytes / total_time / 1e6);
  else printf("%ld decoded, %ld refused by zstd\n", ok, errors);
}
