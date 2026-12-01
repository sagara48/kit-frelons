#pragma once
#include <stdint.h>
#include <stddef.h>
void fr_sha256(const uint8_t *d, size_t n, uint8_t out[32]);
void fr_hmac_sha256(const uint8_t *k, size_t kn, const uint8_t *m, size_t mn, uint8_t out[32]);
