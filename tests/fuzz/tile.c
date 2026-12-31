#include "internal.h"
#include <stdlib.h>
int fuzz_one(const uint8_t *d, size_t n) {
    if (!n) return 0;
    uint8_t *own = malloc(n); memcpy(own, d, n);
    static const om_id ids[] = {{"us-co"}, {"us-ut"}};
    om_tile *t = NULL;
    if (om_tile_read(own + 1, n - 1, own[0] & 1, ids, 2, &t) == OM_OK && t) {
        size_t s = 0;                                            /* everything it says must be there */
        for (int l = 0; l < OM_L_COUNT; ++l) for (uint32_t i = 0; i < t->layers[l].count; ++i) {
            const om_feature *f = t->features + t->layers[l].first + i;
            if (f->name >= 0) s += strlen(t->text + f->name);
            if (f->ref >= 0) s += strlen(t->text + f->ref);
            for (uint32_t k = 0; k < f->count; ++k) { const om_part p = t->parts[f->first + k]; for (uint32_t j = 0; j < p.count; ++j) s += (size_t)t->points[p.first + j].x; }
        }
        volatile size_t keep = s; (void)keep;
        om_tile_drop(t);
    }
    free(own); return 0;
}
