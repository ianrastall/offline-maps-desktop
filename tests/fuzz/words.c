#include "internal.h"
#include <stdlib.h>
int fuzz_one(const uint8_t *d, size_t n) {
    if (n < 3) return 0;
    char *s = malloc(n + 1); memcpy(s, d, n); s[n] = 0;
    const size_t room = 1 + d[0]; char *o = malloc(room);
    om_canonical(s + 2, d[1] & 1, o, room); if (strlen(o) >= room) abort();
    om_match(s + 2, 8, o, room);
    om_category_words(s + 2, o, room);
    om_region_label(s + 2, o, room); om_terrain_credit(s + 2, o, room);
    if (room > 1) { o[0] = 0; const size_t k = om_expand(s + 2, o, 0, room); if (k > room) abort(); }
    free(o); free(s); return 0;
}
