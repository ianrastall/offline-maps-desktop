/* A tile of a downloaded map, as the index for searching takes it */
#define om_make_index om_make_index_here
#include "../../core/index.c"
int fuzz_one(const uint8_t *d, size_t n) {
    if (n < 3) return 0;
    uint8_t *own = malloc(n - 2);
    memcpy(own, d + 2, n - 2);
    maker m = {0};
    UErrorCode e = U_ZERO_ERROR;
    m.rules = ucasemap_open("", 0, &e);
    const int32_t zoom = d[0] % 23;
    if (read_tile(&m, own, n - 2, zoom, d[1] & ((1u << zoom) - 1), 0) == OM_OK && gather_towns(&m)) join(&m);
    free(m.text); free(m.kept); free(m.points.all); free(m.pieces.all); free(m.seen); free(m.towns); free(m.values); free(m.keys);
    ucasemap_close(m.rules);
    free(own);
    return 0;
}
