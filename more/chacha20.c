// ChaCha20, RFC 8439. XORs the key stream into the buffer.
#include "compat.h"
static uint32_t rol(uint32_t x, int n) { return x << n | x >> (32 - n); }
static uint32_t load(const uint8_t p[4]) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
#define QUARTER(a, b, c, d)                    \
  x[a] += x[b]; x[d] = rol(x[d] ^ x[a], 16);   \
  x[c] += x[d]; x[b] = rol(x[b] ^ x[c], 12);   \
  x[a] += x[b]; x[d] = rol(x[d] ^ x[a], 8);    \
  x[c] += x[d]; x[b] = rol(x[b] ^ x[c], 7);

size_t chacha20(uint8_t *__counted_by(n) p, size_t n, const uint8_t *__counted_by(key_size) key, size_t key_size,
                const uint8_t *__counted_by(nonce_size) nonce, size_t nonce_size, uint32_t counter) {
  uint32_t s[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};
  if (key_size != 32 || nonce_size != 12) return 0;
  for (size_t i = 0; i < 8; i++) s[4 + i] = load(key + i * 4);
  for (size_t i = 0; i < 3; i++) s[13 + i] = load(nonce + i * 4);
  for (size_t at = 0; at < n; at += 64) {
    uint32_t x[16];
    uint8_t stream[64];
    s[12] = counter++;
    for (int i = 0; i < 16; i++) x[i] = s[i];
    for (int i = 0; i < 10; i++) {
      QUARTER(0, 4, 8, 12) QUARTER(1, 5, 9, 13) QUARTER(2, 6, 10, 14) QUARTER(3, 7, 11, 15)
      QUARTER(0, 5, 10, 15) QUARTER(1, 6, 11, 12) QUARTER(2, 7, 8, 13) QUARTER(3, 4, 9, 14)
    }
    for (int i = 0; i < 16; i++) {
      uint32_t v = x[i] + s[i];
      for (int b = 0; b < 4; b++) stream[i * 4 + b] = (uint8_t)(v >> (8 * b));
    }
    size_t m = n - at < 64 ? n - at : 64;
    for (size_t i = 0; i < m; i++) p[at + i] ^= stream[i];
    if (n - at <= 64) break;  // at + 64 could wrap around
  }
  return n;
}
