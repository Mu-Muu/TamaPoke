#pragma once
#include <stdlib.h>
enum { MALLOC_CAP_DMA = 1, MALLOC_CAP_INTERNAL = 2, MALLOC_CAP_SPIRAM = 4, MALLOC_CAP_8BIT = 8 };
inline void *heap_caps_aligned_alloc(size_t, size_t n, int) { return malloc(n); }
inline void *heap_caps_malloc(size_t n, int) { return malloc(n); }
inline void *heap_caps_calloc(size_t n, size_t size, int) { return calloc(n, size); }
inline void heap_caps_free(void *p) { free(p); }
