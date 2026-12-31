/* Reads a vector tile (Mapbox Vector Tile 2) in the Shortbread schema, or one of the overview. */
#include "internal.h"
#include "pbf.h"
#include <intrin.h>
#include <stdlib.h>
#include <string.h>

/* What the keys mean to us */
typedef enum key { K_OTHER, K_KIND, K_NAME, K_NAME_EN, K_REF, K_NUMBER, K_POPULATION, K_AREA, K_RANK, K_LEVEL, K_TUNNEL, K_BRIDGE, K_LINK, K_SERVICE,
    K_BICYCLE, K_DISPUTED, K_MARITIME, K_IATA, K_REGION, K_CAPITAL, K_ACCESS, K_RELIGION, K_SHOP, K_AMENITY, K_TOURISM,
    K_HISTORIC, K_LEISURE, K_MAN_MADE, K_COUNT } key;
static const char *const key_names[] = {"", "kind", "name", "name_en", "ref", "housenumber", "population", "way_area", "rank", "admin_level", "tunnel", "bridge", "link", "service",
    "bicycle", "disputed", "maritime", "iata", "region", "capital", "access", "religion", "shop", "amenity", "tourism",
    "historic", "leisure", "man_made"};
typedef struct value { slice text; double amount; int32_t kept; int16_t kind; bool yes, inside; } value;     /* kept: where the copy is, or -1 */

typedef struct maker {
    om_tile *t;
    size_t feature_room, part_room, point_room, text_room;
    value *values;  size_t value_count, value_room;
    uint8_t *keys;  size_t key_count, key_room;
    const om_id *installed;
    int32_t installed_count;
} maker;

static bool grow(void **p, size_t count, size_t *room, size_t each) {
    if (count < *room) return true;
    const size_t n = *room * 2 + 256;
    void *q = realloc(*p, n * each);
    if (!q) return false;
    *p = q;
    *room = n;
    return true;
}
static int32_t keep(maker *m, value *v) {
    if (v->kept >= 0 || !v->text.n) return v->kept;
    om_tile *t = m->t;
    while (t->text_size + v->text.n + 1 > m->text_room) if (!grow((void **)&t->text, m->text_room, &m->text_room, 1)) return -1;
    memcpy(t->text + t->text_size, v->text.p, v->text.n);
    t->text[t->text_size + v->text.n] = 0;
    v->kept = (int32_t)t->text_size;
    t->text_size += v->text.n + 1;
    return v->kept;
}

static int32_t kind_of(slice s) {
    for (int32_t k = 1; k < OM_K_COUNT; ++k) if (is(s, om_kind_names[k])) return k;
    return OM_K_NONE;
}
/* Whether one of the words is the id of an installed region */
static bool any_installed(const maker *m, slice s) {
    for (size_t i = 0; i < s.n;) {
        size_t n = 0;
        while (i + n < s.n && s.p[i + n] != ' ') ++n;
        int32_t low = 0, high = m->installed_count;
        while (low < high) {
            const int32_t at = (low + high) / 2;
            const char *id = m->installed[at].text;
            const size_t length = strlen(id);
            int c = memcmp(id, s.p + i, length < n ? length : n);
            if (!c) c = length < n ? -1 : length > n;
            if (!c) return true;
            if (c < 0) low = at + 1; else high = at;
        }
        i += n + 1;
    }
    return false;
}

/* A file may say anything. What makes no sense is nothing. */
static double within(double v, double least, double most) { return v >= least && v <= most ? v : 0; }
static bool read_value(maker *m, reader v) {
    value w = {.kept = -1, .kind = -1};
    while (more(&v)) {
        const uint32_t tag = number(&v);
        if (tag == 10) w.text = words(&v);
        else if (tag == 21 && v.end - v.p >= 4) { float f; memcpy(&f, v.p, 4); w.amount = f; v.p += 4; }
        else if (tag == 25 && v.end - v.p >= 8) { memcpy(&w.amount, v.p, 8); v.p += 8; }
        else if (tag == 32 || tag == 40) w.amount = (double)number64(&v);
        else if (tag == 48) { const uint64_t n = number64(&v); w.amount = (double)(int64_t)(n >> 1 ^ (0ull - (n & 1))); }
        else if (tag == 56) { w.yes = number(&v) != 0; w.amount = w.yes; }
        else skip(&v, tag);
    }
    if (v.bad || !grow((void **)&m->values, m->value_count, &m->value_room, sizeof *m->values)) return false;
    if (w.text.n) w.inside = any_installed(m, w.text);
    m->values[m->value_count++] = w;
    return true;
}

static int16_t unit_of(uint32_t v, int32_t extent) {
    int64_t n = (int32_t)v;
    if (extent != 4096) n = n * 4096 / extent;
    return (int16_t)(n < -32000 ? -32000 : n > 32000 ? 32000 : n);
}
static om_status read_shape(maker *m, reader g, int32_t extent) {
    om_tile *t = m->t;
    uint32_t x = 0, y = 0;
    bool open = false;
    while (more(&g)) {
        const uint32_t command = number(&g), n = command >> 3, op = command & 7;
        if (op == 7) continue;
        if (n > (size_t)(g.end - g.p) || (op != 1 && op != 2) || (op == 2 && !open)) return OM_ERR_FORMAT;
        for (uint32_t j = 0; j < n; ++j) {
            x += delta(&g);
            y += delta(&g);
            if (g.bad) return OM_ERR_FORMAT;
            if (op == 1) {
                if (!grow((void **)&t->parts, t->part_count, &m->part_room, sizeof *t->parts)) return OM_ERR_MEMORY;
                t->parts[t->part_count++] = (om_part){(uint32_t)t->point_count, 0};
                open = true;
            }
            if (!grow((void **)&t->points, t->point_count, &m->point_room, sizeof *t->points)) return OM_ERR_MEMORY;
            t->points[t->point_count++] = (om_unit){unit_of(x, extent), unit_of(y, extent)};
            ++t->parts[t->part_count - 1].count;
        }
    }
    return g.bad ? OM_ERR_FORMAT : OM_OK;
}

static om_status read_layer(maker *m, reader layer, int32_t which) {
    uint32_t extent = 4096;
    m->value_count = m->key_count = 0;
    for (reader r = layer; more(&r);) {
        const uint32_t tag = number(&r);
        if (tag == 26) {
            const slice s = words(&r);
            if (!grow((void **)&m->keys, m->key_count, &m->key_room, 1)) return OM_ERR_MEMORY;
            uint8_t k = K_OTHER;
            for (uint8_t i = 1; i < K_COUNT; ++i) if (is(s, key_names[i])) k = i;
            m->keys[m->key_count++] = k;
        } else if (tag == 34) {
            const reader v = child(&r);
            if (r.bad || !read_value(m, v)) return OM_ERR_FORMAT;
        } else if (tag == 40) extent = number(&r);
        else skip(&r, tag);
        if (r.bad) return OM_ERR_FORMAT;
    }
    if (extent < 1 || extent > 65536) return OM_ERR_FORMAT;

    om_tile *t = m->t;
    const uint32_t first = (uint32_t)t->feature_count;
    for (reader r = layer; more(&r);) {
        const uint32_t tag = number(&r);
        if (tag != 18) { skip(&r, tag); continue; }
        reader f = child(&r), geometry = {0};
        om_feature out = {.name = -1, .ref = -1, .first = (uint32_t)t->part_count};
        value *name = NULL, *english = NULL, *ref = NULL, *religion = NULL;
        while (more(&f)) {
            const uint32_t field = number(&f);
            if (field == 18) {
                reader tags = child(&f);
                while (more(&tags)) {
                    const uint32_t k = number(&tags), i = number(&tags);
                    if (tags.bad || k >= m->key_count || i >= m->value_count) return OM_ERR_FORMAT;
                    value *v = &m->values[i];
                    switch (m->keys[k]) {
                        case K_KIND: case K_ACCESS:                    /* of public lands: who may go there */
                            if (v->kind < 0) v->kind = (int16_t)kind_of(v->text);
                            if (out.kind == OM_K_NONE) out.kind = (uint8_t)v->kind;
                            break;
                        case K_NAME: name = v; break;
                        case K_NAME_EN: english = v; break;
                        case K_REF: ref = v; break;
                        case K_NUMBER: if (which != OM_L_POIS) name = v; break;        /* a shop has one too, but it is not its name */
                        case K_POPULATION: case K_AREA: case K_RANK: out.amount = (float)within(v->amount, -1e30, 1e30); break;
                        case K_LEVEL: out.level = v->text.n ? (uint8_t)(v->text.p[0] - '0') : (uint8_t)within(v->amount, 0, 255); break;
                        case K_TUNNEL: if (v->yes) out.flags |= OM_F_TUNNEL; break;
                        case K_BRIDGE: if (v->yes) out.flags |= OM_F_BRIDGE; break;
                        case K_LINK: if (v->yes) out.flags |= OM_F_LINK; break;
                        case K_SERVICE: out.flags |= OM_F_SERVICE; break;
                        case K_BICYCLE: if (is(v->text, "designated")) out.flags |= OM_F_BICYCLE; break;
                        case K_DISPUTED: if (v->yes) out.flags |= OM_F_DISPUTED; break;
                        case K_MARITIME: if (v->yes) out.flags |= OM_F_MARITIME; break;
                        case K_IATA: out.airport = true; break;
                        case K_RELIGION: religion = v; break;
                        case K_SHOP: case K_AMENITY: case K_TOURISM: case K_HISTORIC: case K_LEISURE: case K_MAN_MADE:
                            if (which != OM_L_POIS || !v->text.n || is(v->text, "vacant")) break;
                            if (v->kind < 0) v->kind = (int16_t)om_poi_find(v->text.p, v->text.n);
                            om_poi_take(v->kind, m->keys[k] == K_SHOP, false, &out.kind, &out.level);
                            break;
                        case K_REGION: out.inside = v->inside; break;
                        case K_CAPITAL: if (!is(v->text, "none")) out.kind = is(v->text, "country") ? OM_K_CAPITAL : OM_K_STATE_CAPITAL; break;
                        default: break;
                    }
                }
                if (tags.bad) return OM_ERR_FORMAT;
            } else if (field == 24) out.type = (uint8_t)number(&f);
            else if (field == 34) geometry = child(&f);
            else skip(&f, field);
        }
        if (f.bad) return OM_ERR_FORMAT;
        if (out.type < 1 || out.type > 3) continue;
        if (which == OM_L_POIS) {
            if (!out.kind) continue;                                   /* most of them */
            if (religion && religion->text.n) om_poi_take(om_poi_find(religion->text.p, religion->text.n), false, true, &out.kind, &out.level);
        }
        const om_status s = read_shape(m, geometry, (int32_t)extent);
        if (s == OM_ERR_MEMORY) return s;
        if (s != OM_OK) {                                              /* one broken shape does not spoil the rest */
            t->part_count = out.first;
            continue;
        }
        out.count = (uint32_t)t->part_count - out.first;
        if (!out.count) continue;
        if (which >= OM_L_PLACE_LABELS) {
            if (english && english->text.n) name = english;
            if (name) out.name = keep(m, name);
            if (ref) out.ref = keep(m, ref);
        }
        if (!grow((void **)&t->features, t->feature_count, &m->feature_room, sizeof *t->features)) return OM_ERR_MEMORY;
        t->features[t->feature_count++] = out;
    }
    t->layers[which].first = first;
    t->layers[which].count = (uint32_t)t->feature_count - first;
    return OM_OK;
}

om_status om_tile_read(const unsigned char *data, size_t size, bool overview, const om_id *installed, int32_t installed_count, om_tile **tile) {
    *tile = NULL;
    unsigned char *open = NULL;
    if (size > 1 && data[0] == 31 && data[1] == 139) {
        const om_status s = om_gunzip(data, size, 64u << 20, &open, &size);
        if (s != OM_OK) return s;
        data = open;
    }
    maker m = {.t = calloc(1, sizeof *m.t), .installed = installed, .installed_count = overview ? installed_count : 0};
    if (!m.t) { free(open); return OM_ERR_MEMORY; }
    m.t->owners = 1;
    om_status s = OM_OK;
    for (reader r = {.p = data, .end = data + size}; s == OM_OK && more(&r);) {
        const uint32_t tag = number(&r);
        if (tag != 26) { skip(&r, tag); if (r.bad) s = OM_ERR_FORMAT; continue; }
        const reader layer = child(&r);
        slice name = {0};
        for (reader scan = layer; more(&scan) && !name.n;) {
            const uint32_t k = number(&scan);
            if (k == 10) name = words(&scan); else skip(&scan, k);
        }
        if (r.bad) { s = OM_ERR_FORMAT; break; }
        for (int32_t i = 0; i < OM_L_COUNT; ++i) {
            const char *known = om_layer_names[i];
            const bool world = strncmp(known, "overview_", 9) == 0;
            if (world != overview || !is(name, known + (world ? 9 : 0)) || m.t->layers[i].count) continue;
            s = read_layer(&m, layer, i);
            break;
        }
    }
    free(m.values);
    free(m.keys);
    free(open);
    if (s != OM_OK) { om_tile_drop(m.t); return s; }
    *tile = m.t;
    return OM_OK;
}

bool om_build(om_builder *b, int32_t layer, om_feature f, const om_unit *points, uint32_t count, const char *name) {
    om_tile *t = b->t;
    if (!grow((void **)&t->features, t->feature_count, &b->feature_room, sizeof *t->features) || !grow((void **)&t->parts, t->part_count, &b->part_room, sizeof *t->parts)) return false;
    while (t->point_count + count > b->point_room) if (!grow((void **)&t->points, b->point_room, &b->point_room, sizeof *t->points)) return false;
    f.name = f.ref = -1;
    if (name) {
        const size_t n = strlen(name) + 1;
        while (t->text_size + n > b->text_room) if (!grow((void **)&t->text, b->text_room, &b->text_room, 1)) return false;
        memcpy(t->text + t->text_size, name, n);
        f.name = (int32_t)t->text_size;
        t->text_size += n;
    }
    f.first = (uint32_t)t->part_count;
    f.count = 1;
    t->parts[t->part_count++] = (om_part){(uint32_t)t->point_count, count};
    memcpy(t->points + t->point_count, points, count * sizeof *points);
    t->point_count += count;
    if (!t->layers[layer].count) t->layers[layer].first = (uint32_t)t->feature_count;
    ++t->layers[layer].count;
    t->features[t->feature_count++] = f;
    return true;
}

void om_tile_drop(om_tile *t) {
    if (!t || _InterlockedDecrement(&t->owners) > 0) return;
    free(t->features);
    free(t->parts);
    free(t->points);
    free(t->text);
    free(t->heights);
    free(t);
}
size_t om_tile_weight(const om_tile *t) {
    return sizeof *t + t->feature_count * sizeof *t->features + t->part_count * sizeof *t->parts + t->point_count * sizeof *t->points + t->text_size + (t->heights ? OM_GROUND * OM_GROUND * sizeof(float) : 0);
}
