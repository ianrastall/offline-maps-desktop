#include "internal.h"
#include "style.inc"
#include <math.h>

/* Between two stops it is interpolated, beyond them it stays. */
float om_stop_value(const om_stops *s, float zoom, float otherwise) {
    if (!s->count) return otherwise;
    int32_t i = 0;
    while (i < s->count && s->at[i].zoom <= zoom) ++i;
    if (!i) return s->at[0].value;
    if (i == s->count) return s->at[i - 1].value;
    const float across = s->at[i].zoom - s->at[i - 1].zoom, on = zoom - s->at[i - 1].zoom;
    const float t = s->base == 1 ? on / across : (powf(s->base, on) - 1) / (powf(s->base, across) - 1);
    return s->at[i - 1].value + (s->at[i].value - s->at[i - 1].value) * t;
}

bool om_fits(const om_rule *r, int32_t kind, uint32_t flags, int32_t level) {
    for (int32_t i = 0; i < r->count; ++i) {
        const om_condition *c = &om_conditions[r->first + i];
        if (c->kinds[kind >> 6] >> (kind & 63) & 1 && (flags & c->must) == c->must && !(flags & c->no) && (!c->level || c->level == level)) return true;
    }
    return false;
}
