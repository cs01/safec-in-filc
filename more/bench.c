// Times each program and checks its answer. The same file for all three builds; only the calls differ.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define JSMN_HEADER
#include "jsmn.h"
#ifdef CALL_SAFE_C
#include "../loops.h"
#define CHECK(p, n) zcheck((void *)(p), zchecked_mul(n, sizeof *(p)))
#define CHECK_READ(p, n) zcheck_readonly(p, zchecked_mul(n, sizeof *(p)))
static size_t sha256(const uint8_t *p, size_t n, uint8_t *out, size_t out_size) {
  CHECK_READ(p, n); CHECK(out, out_size);
  return zunsafe_buf_call(n, "sha256", p, n, out, out_size);
}
static size_t chacha20(uint8_t *p, size_t n, const uint8_t *key, size_t key_size, const uint8_t *nonce, size_t nonce_size, uint32_t counter) {
  CHECK(p, n); CHECK_READ(key, key_size); CHECK_READ(nonce, nonce_size);
  return zunsafe_buf_call(n, "chacha20", p, n, key, key_size, nonce, nonce_size, counter);
}
static long json_parse(const char *js, size_t len, jsmntok_t *tokens, unsigned num_tokens) {
  CHECK_READ(js, len); CHECK(tokens, num_tokens);
  return (long)zunsafe_buf_call(len, "json_parse", js, len, tokens, num_tokens);
}
#else
size_t sha256(const uint8_t *, size_t, uint8_t *, size_t);
size_t chacha20(uint8_t *, size_t, const uint8_t *, size_t, const uint8_t *, size_t, uint32_t);
long json_parse(const char *, size_t, jsmntok_t *, unsigned);
uint64_t sum(const uint32_t *, size_t), hop(const uint32_t *, size_t), sort(uint32_t *, size_t);
#endif
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static uint64_t hash(const void *v, size_t n) { const uint8_t *p = v; uint64_t h = 1469598103934665603u; for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211u; return h; }
#define TIME(name, before, call, result)                                                             \
  do {                                                                                               \
    double best = 1e9, start = now();                                                                \
    for (int run = 0; run < 400 && now() - start < 0.5; run++) {                                     \
      before; double t = now(); call; t = now() - t; if (t < best) best = t;                         \
    }                                                                                                \
    printf("%s %016llx %.1f\n", name, (unsigned long long)(result), best * 1e6);                     \
  } while (0)
#define TOKENS 1000000
int main(int argc, char **argv) {
  size_t cap = 4u << 20;
  char *js = malloc(cap);
  FILE *f = fopen(argv[1], "rb");
  size_t len = fread(js, 1, cap, f);
  fclose(f);
  char *exact = malloc(len);
  memcpy(exact, js, len);
  jsmntok_t *tok = calloc(TOKENS, sizeof *tok);
  if (argc > 2) {  // corrupted JSON: change a few bytes, or cut it short
    uint32_t r = 1; uint64_t h = 0; long ok = 0, bad = 0;
    // A small complete document, so that many of the changed ones still parse
    char *doc = malloc(60000), *q = malloc(60000);
    size_t small = 0;
    doc[small++] = '[';
    for (int k = 0; k < 300; k++)
      small += (size_t)sprintf(doc + small, "%s{\"id\":%d,\"name\":\"a\\u00e9 \\\"%d\\\"\",\"tags\":[true,null,[-1.5e3,{}]]}", k ? "," : "", k * 7, k);
    doc[small++] = ']';
    for (int k = 0; k < 3000; k++) {
      memcpy(q, doc, small);
      for (int j = 0; j < k % 4; j++) { r = r * 1664525u + 1013904223u; size_t at = (r >> 3) % small; r = r * 1664525u + 1013904223u; q[at] = "{}[]\"\\,:u\0x1"[(r >> 9) % 12]; }
      long n = json_parse(q, k % 5 ? small : r % small, tok, k % 3 ? 20000 : 100);
      if (n < 0) bad++; else { ok++; }
      h = h * 31 + (uint64_t)n + hash(tok, 5000 * sizeof *tok);  // tokens written before an error count too
    }
    printf("%ld parsed, %ld refused, %016llx\n", ok, bad, (unsigned long long)h);
    return 0;
  }
  // Known answers: SHA-256 of "abc", and RFC 8439's first ChaCha20 test (2.4.2)
  uint8_t out[32];
  sha256((const uint8_t *)"abc", 3, out, 32);
  if (out[0] != 0xba || out[1] != 0x78 || out[31] != 0xad) { printf("sha256 is wrong\n"); return 1; }
  uint8_t key[32], nonce[12] = {0, 0, 0, 0, 0, 0, 0, 0x4a}, msg[8] = "Ladies a";
  for (int i = 0; i < 32; i++) key[i] = (uint8_t)i;
  chacha20(msg, 8, key, 32, nonce, 12, 1);
  if (msg[0] != 0x6e || msg[1] != 0x2e || msg[2] != 0x35 || msg[7] != 0x80) { printf("chacha20 is wrong\n"); return 1; }
  long n = 0;
  TIME("json", (void)0, n = json_parse(exact, len, tok, TOKENS), n < 0 ? 0 : hash(tok, (size_t)n * sizeof *tok));
  if (n < 0) return 1;
  TIME("sha256", (void)0, sha256((uint8_t *)exact, len, out, 32), hash(out, 32));
  uint8_t *buf = malloc(len);
  TIME("chacha20", memcpy(buf, js, len), chacha20(buf, len, key, 32, nonce, 12, 1), hash(buf, len));
  size_t N = 65536;
  uint32_t *src = malloc(N * 4), *p = malloc(N * 4), r = 12345;
  for (size_t i = 0; i < N; i++) { r = r * 1664525u + 1013904223u; src[i] = (r >> 4) % N; }
  uint64_t v = 0;
  memcpy(p, src, N * 4);
  TIME("sum", (void)0, v = sum(p, N), v);
  TIME("hop", (void)0, v = hop(p, N), v);
  TIME("sort", memcpy(p, src, N * 4), v = sort(p, N), hash(p, N * 4) + v);
  return 0;
}
