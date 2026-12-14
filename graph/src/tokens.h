#ifndef TOKENS_H
#define TOKENS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define TOKEN_CAP 120
/* Token bytes are TI-84 Plus CE OS tokens, not text or executable code. */
bool tokens_decode(const uint8_t *data,size_t n,char *out,size_t cap);
bool tokens_encode(const char *text,uint8_t *out,size_t *n,size_t cap);
size_t token_width(const uint8_t *data,size_t n);
#endif
