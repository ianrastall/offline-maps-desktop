/* Reads a lossless WebP picture (VP8L), which is how elevation comes. Lossy ones are refused. */
#include "internal.h"
#include <stdlib.h>
#include <string.h>

typedef struct bits { const uint8_t *p, *end; uint64_t hold; int32_t have; int32_t beyond; } bits;     /* beyond: bytes that were not there */
static void fill(bits *b) {
    while (b->have <= 56) {
        if (b->p < b->end) b->hold |= (uint64_t)*b->p++ << b->have; else ++b->beyond;
        b->have += 8;
    }
}
static uint32_t take(bits *b, int32_t n) {
    if (b->have < n) fill(b);
    const uint32_t v = (uint32_t)(b->hold & ((1ull << n) - 1));
    b->hold >>= n;
    b->have -= n;
    return v;
}
static bool ended(const bits *b) { return b->beyond * 8 > b->have; }

/* A code: short ones are looked up, longer ones are counted off. */
enum { QUICK = 8, LONGEST = 15, MOST_GROUPS = 4096, MOST_SYMBOLS = 256 + 24 + 2048 };
typedef struct code { uint16_t quick[1 << QUICK]; uint16_t first[LONGEST + 2], count[LONGEST + 1], start[LONGEST + 1]; uint16_t *sorted; int32_t only; } code;
typedef struct group { code codes[5]; } group;

static bool build(code *c, const uint8_t *lengths, int32_t n) {
    int32_t used = 0, last = 0;
    memset(c->count, 0, sizeof c->count);
    for (int32_t i = 0; i < n; ++i) if (lengths[i]) { ++c->count[lengths[i]]; ++used; last = i; }
    c->only = -1;
    if (used <= 1) { c->only = last; return true; }
    c->sorted = malloc((size_t)used * sizeof *c->sorted);
    if (!c->sorted) return false;
    uint32_t next = 0, at = 0;
    for (int32_t l = 1; l <= LONGEST; ++l) {
        next <<= 1;
        c->first[l] = (uint16_t)next;
        c->start[l] = (uint16_t)at;
        next += c->count[l];
        at += c->count[l];
        if (next > 1u << l) return false;
    }
    if (next != 1u << LONGEST) return false;
    uint16_t place[LONGEST + 1];
    memcpy(place, c->start, sizeof place);
    for (int32_t i = 0; i < n; ++i) if (lengths[i]) c->sorted[place[lengths[i]]++] = (uint16_t)i;
    memset(c->quick, 0, sizeof c->quick);                              /* symbol and length: 12 and 4 bits */
    for (int32_t l = 1; l <= QUICK; ++l) for (int32_t i = 0; i < c->count[l]; ++i) {
        uint32_t word = (uint32_t)c->first[l] + i, turned = 0;
        for (int32_t k = 0; k < l; ++k) turned |= (word >> k & 1) << (l - 1 - k);
        for (uint32_t k = turned; k < 1u << QUICK; k += 1u << l) c->quick[k] = (uint16_t)(c->sorted[c->start[l] + i] << 4 | l);
    }
    return true;
}
static int32_t symbol(bits *b, const code *c) {
    if (c->only >= 0) return c->only;
    if (b->have < LONGEST) fill(b);
    const uint16_t q = c->quick[b->hold & ((1u << QUICK) - 1)];
    if (q) { b->hold >>= q & 15; b->have -= q & 15; return q >> 4; }
    uint32_t word = 0;
    for (int32_t l = 1; l <= LONGEST; ++l) {
        word = word << 1 | (uint32_t)(b->hold >> (l - 1) & 1);
        if (word - c->first[l] < c->count[l]) { b->hold >>= l; b->have -= l; return c->sorted[c->start[l] + word - c->first[l]]; }
    }
    return 0;                                                          /* cannot be: the code is complete */
}

static bool read_code(bits *b, code *c, int32_t n) {
    uint8_t lengths[MOST_SYMBOLS] = {0};
    if (take(b, 1)) {
        const bool two = take(b, 1) != 0;
        const uint32_t a = take(b, take(b, 1) ? 8 : 1);
        if (a >= (uint32_t)n) return false;
        lengths[a] = 1;
        if (two) { const uint32_t z = take(b, 8); if (z >= (uint32_t)n) return false; lengths[z] = 1; }
        return build(c, lengths, n);
    }
    static const uint8_t order[19] = {17, 18, 0, 1, 2, 3, 4, 5, 16, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    uint8_t outer[19] = {0};
    const int32_t many = (int32_t)take(b, 4) + 4;
    for (int32_t i = 0; i < many; ++i) outer[order[i]] = (uint8_t)take(b, 3);
    code lead = {0};
    bool ok = build(&lead, outer, 19);
    int32_t left = n;
    if (ok && take(b, 1)) { const int32_t w = 2 + 2 * (int32_t)take(b, 3); left = 2 + (int32_t)take(b, w); ok = left <= n; }
    uint8_t before = 8;
    for (int32_t i = 0; i < n && ok && left-- > 0;) {
        const int32_t s = symbol(b, &lead);
        if (s < 16) { lengths[i++] = (uint8_t)s; if (s) before = (uint8_t)s; continue; }
        const int32_t again = s == 16 ? 3 + (int32_t)take(b, 2) : s == 17 ? 3 + (int32_t)take(b, 3) : 11 + (int32_t)take(b, 7);
        if (i + again > n) ok = false;
        else { memset(lengths + i, s == 16 ? before : 0, (size_t)again); i += again; }
    }
    free(lead.sorted);
    return ok && !ended(b) && build(c, lengths, n);
}

static int32_t span(bits *b, int32_t s) {
    if (s < 4) return s + 1;
    const int32_t more = (s - 2) >> 1;
    return ((2 + (s & 1)) << more) + (int32_t)take(b, more) + 1;
}
/* Short distances stand for a pixel nearby: the row above it is in, and 8 minus how far to the left. */
static const uint8_t nearby[120] = {
    0x18, 0x07, 0x17, 0x19, 0x28, 0x06, 0x27, 0x29, 0x16, 0x1a, 0x26, 0x2a, 0x38, 0x05, 0x37, 0x39, 0x15, 0x1b, 0x36, 0x3a, 0x25, 0x2b, 0x48, 0x04,
    0x47, 0x49, 0x14, 0x1c, 0x35, 0x3b, 0x46, 0x4a, 0x24, 0x2c, 0x58, 0x45, 0x4b, 0x34, 0x3c, 0x03, 0x57, 0x59, 0x13, 0x1d, 0x56, 0x5a, 0x23, 0x2d,
    0x44, 0x4c, 0x55, 0x5b, 0x33, 0x3d, 0x68, 0x02, 0x67, 0x69, 0x12, 0x1e, 0x66, 0x6a, 0x22, 0x2e, 0x54, 0x5c, 0x43, 0x4d, 0x65, 0x6b, 0x32, 0x3e,
    0x78, 0x01, 0x77, 0x79, 0x53, 0x5d, 0x11, 0x1f, 0x64, 0x6c, 0x42, 0x4e, 0x76, 0x7a, 0x21, 0x2f, 0x75, 0x7b, 0x31, 0x3f, 0x63, 0x6d, 0x52, 0x5e,
    0x00, 0x74, 0x7c, 0x41, 0x4f, 0x10, 0x20, 0x62, 0x6e, 0x30, 0x73, 0x7d, 0x51, 0x5f, 0x40, 0x72, 0x7e, 0x61, 0x6f, 0x50, 0x71, 0x7f, 0x60, 0x70};
#define PARTS(n, bits) (((n) + (1 << (bits)) - 1) >> (bits))

/* Pixels as they are stored, before the transforms are undone. `whole`: the picture itself, which may have several groups of codes. */
static om_status read_pixels(bits *b, int32_t w, int32_t h, bool whole, uint32_t **out) {
    *out = NULL;
    uint32_t cache[2048] = {0};
    const int32_t cache_bits = take(b, 1) ? (int32_t)take(b, 4) : 0;
    if (cache_bits > 11) return OM_ERR_FORMAT;
    uint32_t *which = NULL;
    int32_t block = 0, groups = 1;
    if (whole && take(b, 1)) {
        block = (int32_t)take(b, 3) + 2;
        const om_status s = read_pixels(b, PARTS(w, block), PARTS(h, block), false, &which);
        if (s != OM_OK) return s;
        for (int32_t i = 0; i < PARTS(w, block) * PARTS(h, block); ++i) {
            which[i] = which[i] >> 8 & 0xffff;
            if ((int32_t)which[i] >= groups) groups = (int32_t)which[i] + 1;
        }
    }
    om_status result = groups > MOST_GROUPS ? OM_ERR_FORMAT : OM_OK;
    group *all = result == OM_OK ? calloc((size_t)groups, sizeof *all) : NULL;
    uint32_t *pixels = malloc((size_t)w * h * sizeof *pixels);
    if (result == OM_OK && (!all || !pixels)) result = OM_ERR_MEMORY;
    const int32_t sizes[5] = {256 + 24 + (cache_bits ? 1 << cache_bits : 0), 256, 256, 256, 40};
    for (int32_t g = 0; g < groups && result == OM_OK; ++g) for (int32_t k = 0; k < 5 && result == OM_OK; ++k)
        if (!read_code(b, &all[g].codes[k], sizes[k])) result = OM_ERR_FORMAT;
    const int32_t total = w * h, row = block ? PARTS(w, block) : 0;
    int32_t at = 0, x = 0, y = 0;
#define KEEP(v) do { if (cache_bits) cache[0x1e35a7bdu * (v) >> (32 - cache_bits)] = (v); } while (0)
    while (at < total && result == OM_OK) {
        const group *g = which ? &all[which[(y >> block) * row + (x >> block)]] : all;
        const int32_t s = symbol(b, &g->codes[0]);
        if (s < 256) {
            const uint32_t red = (uint32_t)symbol(b, &g->codes[1]), blue = (uint32_t)symbol(b, &g->codes[2]), alpha = (uint32_t)symbol(b, &g->codes[3]);
            const uint32_t v = alpha << 24 | red << 16 | (uint32_t)s << 8 | blue;
            pixels[at++] = v;
            KEEP(v);
            if (++x == w) { x = 0; ++y; if (ended(b)) result = OM_ERR_FORMAT; }
        } else if (s < 280) {
            const int32_t length = span(b, s - 256), far_code = span(b, symbol(b, &g->codes[4]));
            int32_t back = far_code - 120;
            if (far_code <= 120) { const int32_t n = nearby[far_code - 1]; back = (n >> 4) * w + 8 - (n & 15); if (back < 1) back = 1; }
            if (back > at || length > total - at || ended(b)) { result = OM_ERR_FORMAT; break; }
            for (int32_t i = 0; i < length; ++i, ++at) { pixels[at] = pixels[at - back]; KEEP(pixels[at]); }
            x += length;
            while (x >= w) { x -= w; ++y; }
        } else {
            const uint32_t v = cache[s - 280];
            pixels[at++] = v;
            KEEP(v);
            if (++x == w) { x = 0; ++y; if (ended(b)) result = OM_ERR_FORMAT; }
        }
    }
    if (result == OM_OK && ended(b)) result = OM_ERR_FORMAT;
    for (int32_t g = 0; all && g < groups; ++g) for (int32_t k = 0; k < 5; ++k) free(all[g].codes[k].sorted);
    free(all);
    free(which);
    if (result != OM_OK) { free(pixels); return result; }
    *out = pixels;
    return OM_OK;
}

static uint32_t sum(uint32_t a, uint32_t b) { return ((a & 0xff00ff00u) + (b & 0xff00ff00u) & 0xff00ff00u) | ((a & 0x00ff00ffu) + (b & 0x00ff00ffu) & 0x00ff00ffu); }
static uint32_t half(uint32_t a, uint32_t b) { return ((a ^ b) & 0xfefefefeu) / 2 + (a & b); }
static int32_t part(uint32_t v, int32_t shift) { return (int32_t)(v >> shift & 255); }
static uint32_t clamp(int32_t v) { return (uint32_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
static uint32_t guess(uint32_t mode, uint32_t left, const uint32_t *above) {
    const uint32_t top = above[0], corner = above[-1], right = above[1];
    uint32_t v = 0;
    switch (mode) {
        case 1: return left;
        case 2: return top;
        case 3: return right;
        case 4: return corner;
        case 5: return half(half(left, right), top);
        case 6: return half(left, corner);
        case 7: return half(left, top);
        case 8: return half(corner, top);
        case 9: return half(top, right);
        case 10: return half(half(left, corner), half(top, right));
        case 11: {
            int32_t l = 0, t = 0;
            for (int32_t s = 0; s < 32; s += 8) { l += abs(part(top, s) - part(corner, s)); t += abs(part(left, s) - part(corner, s)); }
            return l < t ? left : top;
        }
        case 12: for (int32_t s = 0; s < 32; s += 8) v |= clamp(part(left, s) + part(top, s) - part(corner, s)) << s; return v;
        case 13: { const uint32_t m = half(left, top); for (int32_t s = 0; s < 32; s += 8) v |= clamp(part(m, s) + (part(m, s) - part(corner, s)) / 2) << s; return v; }
        default: return 0xff000000u;
    }
}
static void unpredict(uint32_t *p, int32_t w, int32_t h, int32_t block, const uint32_t *modes) {
    p[0] = sum(p[0], 0xff000000u);
    for (int32_t x = 1; x < w; ++x) p[x] = sum(p[x], p[x - 1]);
    for (int32_t y = 1; y < h; ++y) {
        uint32_t *row = p + (size_t)y * w;
        const uint32_t *m = modes + (size_t)(y >> block) * PARTS(w, block);
        row[0] = sum(row[0], row[-w]);
        for (int32_t x = 1; x < w; ++x) row[x] = sum(row[x], guess(m[x >> block] >> 8 & 15, row[x - 1], row + x - w));
    }
}
static void uncross(uint32_t *p, int32_t w, int32_t h, int32_t block, const uint32_t *by) {
    for (int32_t y = 0; y < h; ++y) for (int32_t x = 0; x < w; ++x) {
        const uint32_t m = by[(size_t)(y >> block) * PARTS(w, block) + (x >> block)], v = *p;
        const int32_t odd = (int8_t)(v >> 8);
        const int32_t red = part(v, 16) + ((int8_t)m * odd >> 5) & 255;
        const int32_t blue = part(v, 0) + ((int8_t)(m >> 8) * odd >> 5) + ((int8_t)(m >> 16) * (int8_t)red >> 5) & 255;
        *p++ = (v & 0xff00ff00u) | (uint32_t)red << 16 | (uint32_t)blue;
    }
}

om_status om_webp_read(const unsigned char *data, size_t size, int32_t width, int32_t height, uint32_t **out) {
    *out = NULL;
    if (size < 25 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WEBPVP8L", 8) || data[20] != 0x2f) return OM_ERR_FORMAT;
    bits b = {.p = data + 21, .end = data + size};
    if ((int32_t)take(&b, 14) + 1 != width || (int32_t)take(&b, 14) + 1 != height) return OM_ERR_FORMAT;
    take(&b, 1);
    if (take(&b, 3)) return OM_ERR_FORMAT;
    struct { int32_t kind, block, width; uint32_t *data; } steps[4] = {0};
    int32_t n = 0, w = width;
    uint32_t seen = 0, *p = NULL;
    om_status s = OM_OK;
    while (s == OM_OK && take(&b, 1)) {
        const int32_t kind = (int32_t)take(&b, 2);
        if (seen >> kind & 1) { s = OM_ERR_FORMAT; break; }
        seen |= 1u << kind;
        steps[n].kind = kind;
        steps[n].width = w;
        /* Leave this a switch: with "if (kind < 2) ... else if (kind == 3)", Visual C++ 14.52 at /O2 takes the wrong branch. */
        switch (kind) {
        case 0: case 1:
            steps[n].block = (int32_t)take(&b, 3) + 2;
            s = read_pixels(&b, PARTS(w, steps[n].block), PARTS(height, steps[n].block), false, &steps[n].data);
            break;
        case 3: {
            const int32_t colors = (int32_t)take(&b, 8) + 1;
            uint32_t *some;
            s = read_pixels(&b, colors, 1, false, &some);
            if (s != OM_OK) break;                                     /* and the loop ends too */
            steps[n].data = calloc(256, sizeof *some);
            if (steps[n].data) for (int32_t i = 0; i < colors; ++i) steps[n].data[i] = i ? sum(some[i], steps[n].data[i - 1]) : some[0];
            else s = OM_ERR_MEMORY;
            free(some);
            steps[n].block = colors > 16 ? 0 : colors > 4 ? 1 : colors > 2 ? 2 : 3;
            w = PARTS(w, steps[n].block);
            break;
        }
        default: break;
        }
        ++n;
    }
    if (s == OM_OK) s = read_pixels(&b, w, height, true, &p);
    for (int32_t i = n - 1; i >= 0 && s == OM_OK; --i) switch (steps[i].kind) {
        case 0: unpredict(p, steps[i].width, height, steps[i].block, steps[i].data); break;
        case 1: uncross(p, steps[i].width, height, steps[i].block, steps[i].data); break;
        case 2:
            for (int32_t k = 0; k < steps[i].width * height; ++k) { const uint32_t g = p[k] >> 8 & 255; p[k] = (p[k] & 0xff00ff00u) | ((p[k] & 0x00ff00ffu) + (g << 16 | g) & 0x00ff00ffu); }
            break;
        default: {
            const int32_t each = 8 >> steps[i].block, from = PARTS(steps[i].width, steps[i].block);
            uint32_t *q = malloc((size_t)steps[i].width * height * sizeof *q);
            if (!q) { s = OM_ERR_MEMORY; break; }
            for (int32_t y = 0; y < height; ++y) for (int32_t x = 0; x < steps[i].width; ++x) {
                const uint32_t many = p[(size_t)y * from + (x >> steps[i].block)] >> 8 & 255;
                q[(size_t)y * steps[i].width + x] = steps[i].data[many >> (x & (1 << steps[i].block) - 1) * each & (1u << each) - 1];
            }
            free(p);
            p = q;
        }
    }
    for (int32_t i = 0; i < 4; ++i) free(steps[i].data);
    if (s != OM_OK) { free(p); return s; }
    *out = p;
    return OM_OK;
}
