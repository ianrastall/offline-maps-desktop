/* Reads protocol buffers, which vector tiles are made of. */
#ifndef OM_PBF_H
#define OM_PBF_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct reader { const uint8_t *p, *end; bool bad; } reader;
typedef struct slice { const uint8_t *p; size_t n; } slice;

static inline bool more(const reader *r) { return r->p < r->end && !r->bad; }
static inline uint64_t number64(reader *r) {
    uint64_t v = 0;
    for (int32_t shift = 0; shift < 70 && r->p < r->end; shift += 7) {
        const uint8_t c = *r->p++;
        if (shift < 64) v |= (uint64_t)(c & 127) << shift;
        if (c < 128) return v;
    }
    r->bad = true;
    return 0;
}
static inline uint32_t number(reader *r) {
    if (r->p < r->end && *r->p < 128) return *r->p++;
    return (uint32_t)number64(r);
}
static inline uint32_t delta(reader *r) { const uint32_t v = number(r); return v >> 1 ^ (0u - (v & 1)); }
static inline reader child(reader *r) {
    const uint64_t n = number64(r);
    if (r->bad || n > (size_t)(r->end - r->p)) { r->bad = true; return (reader){.p = r->end, .end = r->end}; }
    r->p += n;
    return (reader){.p = r->p - n, .end = r->p};
}
static inline slice words(reader *r) { const reader c = child(r); return (slice){c.p, (size_t)(c.end - c.p)}; }
static inline void skip(reader *r, uint32_t tag) {
    const uint32_t kind = tag & 7;
    if (kind == 0) number64(r);
    else if (kind == 2) child(r);
    else if (kind == 1 || kind == 5) {
        const ptrdiff_t n = kind == 1 ? 8 : 4;
        if (r->end - r->p < n) r->bad = true; else r->p += n;
    } else r->bad = true;
}
static inline bool is(slice s, const char *t) { return s.n == strlen(t) && memcmp(s.p, t, s.n) == 0; }
#endif
