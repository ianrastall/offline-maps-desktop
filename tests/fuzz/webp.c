#include "internal.h"
#include <stdlib.h>
int fuzz_one(const uint8_t *d, size_t n) {
    uint8_t *own = malloc(n ? n : 1); memcpy(own, d, n);
    uint32_t *o = NULL; int w = 512, h = 512;
    if (n > 25) { const uint32_t v = own[21] | own[22] << 8 | own[23] << 16 | (uint32_t)own[24] << 24; w = (int)(v & 0x3fff) + 1; h = (int)(v >> 14 & 0x3fff) + 1; if ((long long)w * h > 1 << 20) w = h = 512; }
    if (om_webp_read(own, n, w, h, &o) == OM_OK) { volatile uint32_t k = o[(size_t)w * (size_t)h - 1]; (void)k; free(o); }
    free(own); return 0;
}
