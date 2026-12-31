#include "internal.h"
#include <stdlib.h>
int fuzz_one(const uint8_t *d, size_t n) {
    uint8_t *own = malloc(n ? n : 1); memcpy(own, d, n);
    unsigned char *o = NULL; size_t l = 0;
    if (om_gunzip(own, n, 1 << 20, &o, &l) == OM_OK) { volatile unsigned char k = l ? o[l - 1] : 0; (void)k; free(o); }
    free(own); return 0;
}
