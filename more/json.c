// jsmn with one entry point that takes plain buffers. Returns the number of tokens, or an error below zero.
#define JSMN_STATIC
#include "jsmn.h"
long json_parse(const char *__counted_by(len) js, size_t len, jsmntok_t *__counted_by(num_tokens) tokens, unsigned num_tokens) {
  jsmn_parser parser;
  jsmn_init(&parser);
  return jsmn_parse(&parser, js, len, tokens, num_tokens);
}
