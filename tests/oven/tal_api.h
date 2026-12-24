#pragma once
#include <stdint.h>
#include <stdlib.h>
#define OPRT_OK 0
#define tal_kv_free free
int tal_kv_get(const char *key, uint8_t **buf, size_t *len);
int tal_kv_set(const char *key, const void *buf, size_t len);
