/* Unpacks gzip (RFC 1951 and 1952). The size in the last four bytes sets the room, and the checksum is verified. */
#include "internal.h"
#include <stdlib.h>
#include <string.h>

enum { FAST = 10, LONGEST = 15 };

typedef struct bits { const uint8_t *next, *end; uint64_t held; uint32_t count, beyond; } bits;

/* At least 56 bits. After the end come zeros, which are counted. */
static void refill(bits *b) {
    if (b->end - b->next >= 8) {
        uint64_t v;
        memcpy(&v, b->next, 8);
        b->held |= v << b->count;
        b->next += (63 - b->count) >> 3;
        b->count |= 56;
        return;
    }
    while (b->count <= 56) {
        if (b->next < b->end) b->held |= (uint64_t)*b->next++ << b->count;
        else ++b->beyond;
        b->count += 8;
    }
}
static uint32_t take(bits *b, uint32_t n) {
    const uint32_t v = (uint32_t)(b->held & ((1ull << n) - 1));
    b->held >>= n;
    b->count -= n;
    return v;
}

/* Short codes are looked up; long ones are followed bit by bit. */
typedef struct codes { uint16_t fast[1 << FAST], count[LONGEST + 1], symbol[288]; } codes;     /* fast: symbol * 16 + length */

static bool make_codes(codes *c, const uint8_t *length, int32_t n) {
    memset(c->count, 0, sizeof c->count);
    memset(c->fast, 0, sizeof c->fast);
    for (int32_t i = 0; i < n; ++i) ++c->count[length[i]];
    c->count[0] = 0;
    int32_t left = 1, used = 0;
    uint16_t at[LONGEST + 2] = {0};
    uint32_t next[LONGEST + 2] = {0};
    for (int32_t l = 1; l <= LONGEST; ++l) {
        left = left * 2 - c->count[l];
        if (left < 0) return false;
        used += c->count[l];
        at[l + 1] = (uint16_t)(at[l] + c->count[l]);
        next[l + 1] = (next[l] + c->count[l]) << 1;
    }
    if (left > 0 && used > 1) return false;
    for (int32_t i = 0; i < n; ++i) {
        const uint32_t l = length[i];
        if (!l) continue;
        c->symbol[at[l]++] = (uint16_t)i;
        uint32_t code = next[l]++, turned = 0;
        if (l > FAST) continue;
        for (uint32_t k = 0; k < l; ++k, code >>= 1) turned = turned << 1 | (code & 1);
        for (; turned < 1u << FAST; turned += 1u << l) c->fast[turned] = (uint16_t)(i << 4 | l);
    }
    return true;
}
static int32_t symbol(const codes *c, bits *b) {
    const uint32_t f = c->fast[b->held & ((1u << FAST) - 1)];
    if (f) { take(b, f & 15); return (int32_t)(f >> 4); }
    int32_t code = 0, first = 0, index = 0;
    for (uint32_t l = 1; l <= LONGEST; ++l) {
        code |= (int32_t)(b->held >> (l - 1) & 1);
        const int32_t n = c->count[l];
        if (code - n < first) { take(b, l); return c->symbol[index + code - first]; }
        index += n;
        first = (first + n) << 1;
        code <<= 1;
    }
    return -1;
}

static bool read_codes(bits *b, codes *letters, codes *distances) {
    static const uint8_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    uint8_t length[320] = {0};
    refill(b);
    const int32_t n = (int32_t)take(b, 5) + 257, m = (int32_t)take(b, 5) + 1, k = (int32_t)take(b, 4) + 4;
    if (n > 286 || m > 30) return false;
    for (int32_t i = 0; i < k; ++i) { refill(b); length[order[i]] = (uint8_t)take(b, 3); }
    if (!make_codes(letters, length, 19)) return false;
    memset(length, 0, sizeof length);
    for (int32_t i = 0; i < n + m;) {
        refill(b);
        const int32_t s = symbol(letters, b);
        if (s < 0) return false;
        if (s < 16) { length[i++] = (uint8_t)s; continue; }
        if (s == 16 && i == 0) return false;
        const uint8_t v = s == 16 ? length[i - 1] : 0;
        int32_t again = s == 16 ? 3 + (int32_t)take(b, 2) : s == 17 ? 3 + (int32_t)take(b, 3) : 11 + (int32_t)take(b, 7);
        if (again > n + m - i) return false;
        while (again--) length[i++] = v;
    }
    return length[256] && make_codes(letters, length, n) && make_codes(distances, length + n, m);
}

static bool unpack(bits *b, uint8_t *out, size_t room) {
    static const uint16_t base[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const uint8_t more[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const uint16_t far_base[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
        8193, 12289, 16385, 24577};
    codes letters, distances;
    size_t at = 0;
    for (bool last = false; !last;) {
        refill(b);
        if (b->beyond > 16) return false;
        last = take(b, 1);
        const uint32_t kind = take(b, 2);
        if (kind == 0) {
            take(b, b->count & 7);
            refill(b);
            const uint32_t n = take(b, 16);
            if ((n ^ take(b, 16)) != 0xffff) return false;
            /* What is held goes back first. */
            const size_t held = b->count / 8;
            if (b->beyond) return false;
            b->next -= held;
            b->held = 0;
            b->count = 0;
            if (n > (size_t)(b->end - b->next) || n > room - at) return false;
            memcpy(out + at, b->next, n);
            b->next += n;
            at += n;
            continue;
        }
        if (kind == 3) return false;
        if (kind == 1) {
            uint8_t length[288];
            for (int32_t i = 0; i < 288; ++i) length[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            make_codes(&letters, length, 288);
            memset(length, 5, 32);
            make_codes(&distances, length, 32);
        } else if (!read_codes(b, &letters, &distances)) return false;
        for (;;) {
            refill(b);
            if (b->beyond > 16) return false;
            const int32_t s = symbol(&letters, b);
            if (s < 0) return false;
            if (s < 256) {
                if (at == room) return false;
                out[at++] = (uint8_t)s;
                continue;
            }
            if (s == 256) break;
            if (s > 285) return false;
            const size_t n = base[s - 257] + take(b, more[s - 257]);
            const int32_t d = symbol(&distances, b);
            if (d < 0 || d > 29) return false;
            const size_t back = far_base[d] + take(b, d < 4 ? 0 : (uint32_t)(d / 2 - 1));
            if (back > at || n > room - at) return false;
            const uint8_t *from = out + at - back;
            uint8_t *to = out + at;
            at += n;
            if (back >= 8 && room - at >= 8) for (size_t i = 0; i < n; i += 8) memcpy(to + i, from + i, 8);
            else for (size_t i = 0; i < n; ++i) to[i] = from[i];
        }
    }
    return at == room && b->beyond <= b->count / 8;
}

static uint32_t checksum(const uint8_t *p, size_t n) {
    uint32_t t[8][256];
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t v = i;
        for (int32_t k = 0; k < 8; ++k) v = v >> 1 ^ (v & 1 ? 0xedb88320u : 0);
        t[0][i] = v;
    }
    for (uint32_t i = 0; i < 256; ++i) for (int32_t k = 1; k < 8; ++k) t[k][i] = t[k - 1][i] >> 8 ^ t[0][t[k - 1][i] & 255];
    uint32_t c = 0xffffffffu;
    for (; n >= 8; p += 8, n -= 8) {
        uint32_t a, b;
        memcpy(&a, p, 4);
        memcpy(&b, p + 4, 4);
        a ^= c;
        c = t[7][a & 255] ^ t[6][a >> 8 & 255] ^ t[5][a >> 16 & 255] ^ t[4][a >> 24] ^ t[3][b & 255] ^ t[2][b >> 8 & 255] ^ t[1][b >> 16 & 255] ^ t[0][b >> 24];
    }
    while (n--) c = c >> 8 ^ t[0][(c ^ *p++) & 255];
    return ~c;
}

om_status om_gunzip(const unsigned char *data, size_t size, size_t limit, unsigned char **out, size_t *length) {
    *out = NULL;
    *length = 0;
    if (size < 18 || data[0] != 31 || data[1] != 139 || data[2] != 8 || data[3] & 0xe0) return OM_ERR_FORMAT;
    const unsigned char flags = data[3], *p = data + 10, *end = data + size - 8;
    if (flags & 4) {
        if (end - p < 2) return OM_ERR_FORMAT;
        const ptrdiff_t n = p[0] | p[1] << 8;
        p += 2;
        if (end - p < n) return OM_ERR_FORMAT;
        p += n;
    }
    for (int32_t i = 0; i < 2; ++i) if (flags & (8 << i)) {          /* name, remark */
        p = memchr(p, 0, (size_t)(end - p));
        if (!p) return OM_ERR_FORMAT;
        ++p;
    }
    if (flags & 2) p += 2;
    if (p > end) return OM_ERR_FORMAT;
    uint32_t sum, n;
    memcpy(&sum, end, 4);
    memcpy(&n, end + 4, 4);
    if (n > limit || n / 1100 > size) return OM_ERR_FORMAT;          /* nothing packs better than 1032 to 1 */
    unsigned char *room = malloc((size_t)n + 1);
    if (!room) return OM_ERR_MEMORY;
    bits b = {.next = p, .end = end};
    if (!unpack(&b, room, n) || checksum(room, n) != sum) { free(room); return OM_ERR_FORMAT; }
    *out = room;
    *length = n;
    return OM_OK;
}
