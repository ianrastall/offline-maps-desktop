/* The lie of the land: shading by a light from the north-west, and contour lines. */
#include "internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* `w` by `h` heights beginning at this pixel of the whole world at level z. Where nothing is known: NAN. False: nothing is known at all. */
static bool heights(om_map *m, int32_t z, int32_t left, int32_t top, int32_t w, int32_t h, float *out, om_status *s) {
    const int32_t tiles = 1 << z;
    bool any = false;
    for (int32_t i = 0; i < w * h; ++i) out[i] = NAN;
    for (int32_t ty = (int32_t)floor(top / (double)OM_GROUND); ty * OM_GROUND < top + h; ++ty) for (int32_t tx = (int32_t)floor(left / (double)OM_GROUND); tx * OM_GROUND < left + w; ++tx) {
        if (ty < 0 || ty >= tiles) continue;
        om_tile *t = om_ground(m, z, ((tx % tiles) + tiles) % tiles, ty, s);
        if (!t) continue;
        any = true;
        const int32_t x0 = tx * OM_GROUND > left ? tx * OM_GROUND : left, x1 = (tx + 1) * OM_GROUND < left + w ? (tx + 1) * OM_GROUND : left + w;
        const int32_t y0 = ty * OM_GROUND > top ? ty * OM_GROUND : top, y1 = (ty + 1) * OM_GROUND < top + h ? (ty + 1) * OM_GROUND : top + h;
        for (int32_t y = y0; y < y1; ++y) memcpy(out + (size_t)(y - top) * w + (x0 - left), t->heights + (size_t)(y - ty * OM_GROUND) * OM_GROUND + (x0 - tx * OM_GROUND), (size_t)(x1 - x0) * sizeof *out);
        om_tile_drop(t);
    }
    return any;
}

/* As MapLibre does it, with its light from 335 degrees and a strength of 0.45. Every tone is a grey: what it adds, and how much of the map it hides. */
enum { SLOPES = 1024 };
#define STRENGTH .45f
#define SHADOW 0.0f
#define HIGHLIGHT 156.0f
#define ACCENT 26.0f
typedef struct tone { float grey, hides; } tone;
static tone shaded(float dx, float dy, const float (*slopes)[2]) {
    const float steep = sqrtf(dx * dx + dy * dy), at = steep / (1 + steep) * (SLOPES - 1);
    const int32_t i = (int32_t)at;
    const float t = at - (float)i, *a = slopes[i], *b = slopes[i + 1];
    const float sine = (a[0] + (b[0] - a[0]) * t) * STRENGTH * 2, accent = (a[1] + (b[1] - a[1]) * t) * STRENGTH * 2;
    /* 0 on the side in the shadow, 1 on the side in the light */
    const float turn = (atan2f(dy, -dx) + (335.0f + 180) * 3.14159265f / 180) / 3.14159265f + .5f;
    const float light = fabsf(turn - 2 * floorf(turn / 2) - 1);
    return (tone){ACCENT * accent * (1 - sine) + (SHADOW + (HIGHLIGHT - SHADOW) * light) * sine, accent * (1 - sine) + sine};
}

om_status om_shade(om_map *m, om_square q, uint32_t *pixels, size_t stride) {
    const int32_t z = q.z > OM_GROUND_DEEPEST ? OM_GROUND_DEEPEST : q.z;
    if (!om_has_ground(m, z, q.x >> (q.z - z), q.y >> (q.z - z))) return OM_OK;
    /* Which pixels of the ground lie under the square, with one more around them to interpolate and one to tell the slope */
    const double span = OM_GROUND / (double)(1 << (q.z - z)), left = q.x * span - .5, top = q.y * span - .5, step = span / q.size;
    const int32_t x0 = (int32_t)floor(left), y0 = (int32_t)floor(top), w = (int32_t)floor(left + span) - x0 + 2, h = (int32_t)floor(top + span) - y0 + 2, wide = w + 2;
    float *ground = malloc((size_t)wide * (h + 2) * sizeof *ground);
    tone *tones = malloc((size_t)w * h * sizeof *tones), *row = malloc((size_t)w * sizeof *row);
    struct { int32_t at; float on; } *columns = malloc((size_t)q.size * sizeof *columns);
    om_status s = OM_OK;
    if (!ground || !tones || !row || !columns) s = OM_ERR_MEMORY;
    if (s == OM_OK && heights(m, z, x0 - 1, y0 - 1, wide, h + 2, ground, &s)) {
        float slopes[SLOPES + 1][2];
        const double base = 1.875 - STRENGTH * 1.75, most = 1.5707963267949;
        for (int32_t i = 0; i <= SLOPES; ++i) {
            const double t = i < SLOPES - 1 ? (double)i / (SLOPES - 1) : 1 - 1e-6, angle = (pow(base, atan(1.25 * t / (1 - t))) - 1) / (pow(base, most) - 1) * most;
            slopes[i][0] = (float)sin(angle);
            slopes[i][1] = (float)(1 - cos(angle));
        }
        /* Farther away, hills are drawn steeper than they are. */
        const double factor = z < 2 ? .4 : z < 4.5 ? .35 : .3, scale = OM_GROUND * (double)(1 << z) / (8 * 40075016.7) * pow(2, (15 - z) * factor);
        for (int32_t y = 0; y < h; ++y) {
            const double lat = om_to_degrees((om_point){0, (y0 + y + .5) / OM_GROUND / (1 << z)}).y;
            const float by = (float)(scale / cos(lat * 3.14159265358979 / 180));
            const float *a = ground + (size_t)y * wide, *b = a + wide, *c = b + wide;
            for (int32_t x = 0; x < w; ++x, ++a, ++b, ++c) {
                const float mid = b[1];
                tone *to = &tones[(size_t)y * w + x];
                *to = (tone){0};
                if (isnan(mid)) continue;
#define OR(v) (isnan(v) ? mid : (v))
                const float dx = (OR(c[2]) - OR(a[0])) + (OR(a[2]) - OR(c[0])) + 2 * (OR(b[2]) - OR(b[0]));
                const float dy = (OR(c[2]) - OR(a[0])) - (OR(a[2]) - OR(c[0])) + 2 * (OR(c[1]) - OR(a[1]));
                if (dx != 0 || dy != 0) *to = shaded(dx * by, dy * by, slopes);
            }
        }
        for (int32_t x = 0; x < q.size; ++x) {
            const double at = left + (x + .5) * step - x0;
            columns[x].at = (int32_t)at;
            columns[x].on = (float)(at - columns[x].at);
        }
        for (int32_t y = 0; y < q.size; ++y) {
            const double at = top + (y + .5) * step - y0;
            const int32_t i = (int32_t)at;
            const float on = (float)(at - i);
            const tone *a = tones + (size_t)i * w, *b = a + w;
            for (int32_t x = 0; x < w; ++x) row[x] = (tone){a[x].grey + (b[x].grey - a[x].grey) * on, a[x].hides + (b[x].hides - a[x].hides) * on};
            uint32_t *p = pixels + (size_t)y * stride;
            for (int32_t x = 0; x < q.size; ++x) {
                const tone *r = &row[columns[x].at];
                const float t = columns[x].on, hides = r[0].hides + (r[1].hides - r[0].hides) * t;
                if (hides < .004f) continue;
                const uint32_t keeps = (uint32_t)((1 - hides) * 65536), adds = (uint32_t)((r[0].grey + (r[1].grey - r[0].grey) * t) * 65536) + 32768, v = p[x];
                p[x] = 0xff000000u | ((v >> 16 & 255) * keeps + adds) >> 16 << 16 | ((v >> 8 & 255) * keeps + adds) >> 16 << 8 | ((v & 255) * keeps + adds) >> 16;
            }
        }
    }
    free(ground);
    free(tones);
    free(row);
    free(columns);
    return s;
}

/* ---- Contour lines: every cell between four heights is crossed by a piece of each line that lies between them. ---- */
typedef struct piece { int32_t level; uint32_t from, to; } piece;      /* from one edge of the cell to another, the higher ground on the left */
enum { MOST_PIECES = 3 << 19 };
typedef struct tracer { const float *v; int32_t w, unit, offset; float step; } tracer;

static om_unit crossing(const tracer *t, uint32_t edge, float height) {
    const uint32_t node = edge / 2;
    const int32_t x = (int32_t)(node % (uint32_t)t->w), y = (int32_t)(node / (uint32_t)t->w);
    const float a = t->v[node], b = t->v[node + (edge & 1 ? t->w : 1)], on = b == a ? .5f : fmaxf(0, fminf(1, (height - a) / (b - a)));
    const float px = (float)x + (edge & 1 ? 0 : on), py = (float)y + (edge & 1 ? on : 0);
    return (om_unit){(int16_t)lroundf(px * t->unit + t->offset), (int16_t)lroundf(py * t->unit + t->offset)};
}
static int by_level(const void *a, const void *b) { const int32_t p = ((const piece *)a)->level, q = ((const piece *)b)->level; return p < q ? -1 : p > q; }

om_status om_contours(om_map *m, int32_t z, int32_t x, int32_t y, bool feet, om_tile **tile) {
    *tile = NULL;
    static const struct { int32_t minor, major; } apart[2][5] = {{{50, 250}, {25, 100}, {20, 100}, {20, 100}, {10, 50}}, {{200, 1000}, {100, 500}, {50, 250}, {50, 250}, {20, 100}}};
    const int32_t which = z - OM_CONTOURS_FROM < 0 ? 0 : z - OM_CONTOURS_FROM > 4 ? 4 : z - OM_CONTOURS_FROM, major = apart[feet][which].major;
    int32_t minor = apart[feet][which].minor;
    /* One level less deep is smooth enough. */
    const int32_t gz = z - 1 < OM_GROUND_DEEPEST ? z - 1 : OM_GROUND_DEEPEST, cells = OM_GROUND >> (z - gz), w = cells + 2;
    float *v = malloc((size_t)w * w * sizeof *v);
    if (!v) return OM_ERR_MEMORY;
    om_status s = OM_OK;
    if (!heights(m, gz, x * cells - 1, y * cells - 1, w, w, v, &s)) { free(v); return s; }
    if (feet) for (int32_t i = 0; i < w * w; ++i) v[i] *= 3.28084f;

    size_t count = 0, room = 1 << 14;
    piece *all = malloc(room * sizeof *all);
    bool whole = false;
    while (all && !whole) {
        whole = true;
        count = 0;
        const float each = 1.0f / (float)minor;
        for (int32_t cy = 0; cy + 1 < w && whole && all; ++cy) for (int32_t cx = 0; cx + 1 < w && whole; ++cx) {
            const uint32_t node = (uint32_t)(cy * w + cx);
            const float a = v[node], b = v[node + 1], c = v[node + w + 1], d = v[node + w];
            if (isnan(a + b + c + d)) continue;
            const float low = fminf(fminf(a, b), fminf(c, d)), high = fmaxf(fmaxf(a, b), fmaxf(c, d));
            const uint32_t top = node * 2, left = node * 2 + 1, right = left + 2, bottom = (node + w) * 2;
            for (int32_t k = (int32_t)floorf(low * each) + 1; (float)k * minor <= high; ++k) {
                const float at = (float)(k * minor);
                const int32_t corners = (a >= at) | (b >= at) << 1 | (c >= at) << 2 | (d >= at) << 3;
                if (corners == 0 || corners == 15) continue;
                if (count + 2 > room) {
                    if (room >= MOST_PIECES) { whole = false; break; }
                    piece *more = realloc(all, (room *= 2) * sizeof *all);
                    if (!more) { free(all); all = NULL; break; }
                    all = more;
                }
#define PIECE(f, t) all[count++] = (piece){k, f, t}
                const bool joined = a + b + c + d >= at * 4;
                switch (corners) {
                    case 1: PIECE(top, left); break;            case 14: PIECE(left, top); break;
                    case 2: PIECE(right, top); break;           case 13: PIECE(top, right); break;
                    case 4: PIECE(bottom, right); break;        case 11: PIECE(right, bottom); break;
                    case 8: PIECE(left, bottom); break;         case 7: PIECE(bottom, left); break;
                    case 3: PIECE(right, left); break;          case 12: PIECE(left, right); break;
                    case 6: PIECE(bottom, top); break;          case 9: PIECE(top, bottom); break;
                    case 5: if (joined) { PIECE(top, right); PIECE(bottom, left); } else { PIECE(top, left); PIECE(bottom, right); } break;
                    default: if (joined) { PIECE(left, top); PIECE(right, bottom); } else { PIECE(right, top); PIECE(left, bottom); } break;
                }
            }
            if (!all) break;
        }
        /* Cliffs that would take too many lines get the thick ones only. */
        if (!whole && minor == major) whole = true; else if (!whole) minor = major;
    }
    const size_t edges = (size_t)w * w * 2;
    uint32_t *next = all ? calloc(edges, sizeof *next) : NULL;         /* where the line goes from this edge, and 1 more */
    uint8_t *reached = all ? calloc(edges, 1) : NULL;
    om_unit *line = all ? malloc((count + 1) * sizeof *line) : NULL;
    om_builder b = {.t = calloc(1, sizeof *b.t)};
    if (!next || !reached || !line || !b.t) s = OM_ERR_MEMORY;
    else {
        b.t->owners = 1;
        qsort(all, count, sizeof *all, by_level);
        const tracer t = {.v = v, .w = w, .unit = 4096 / cells, .offset = -4096 / cells / 2};
        for (size_t first = 0; first < count && s == OM_OK;) {
            size_t last = first;
            const int32_t level = all[first].level, height = level * minor;
            for (; last < count && all[last].level == level; ++last) { next[all[last].from] = all[last].to + 1; reached[all[last].to] = 1; }
            char name[24] = "";
            const bool thick = height % major == 0;
            if (thick) {
                const int32_t size = abs(height);
                const char *sign = height < 0 ? "\xe2\x88\x92" : "";
                if (size >= 1000) snprintf(name, sizeof name, "%s%d,%03d %s", sign, size / 1000, size % 1000, feet ? "ft" : "m"); else snprintf(name, sizeof name, "%s%d %s", sign, size, feet ? "ft" : "m");
            }
            /* First the lines that end somewhere, then the rings */
            for (int32_t rings = 0; rings < 2; ++rings) for (size_t i = first; i < last && s == OM_OK; ++i) {
                uint32_t edge = all[i].from;
                if (!next[edge] || (!rings && reached[edge])) continue;
                uint32_t n = 0;
                line[n++] = crossing(&t, edge, (float)height);
                while (next[edge]) {
                    const uint32_t to = next[edge] - 1;
                    next[edge] = 0;
                    edge = to;
                    const om_unit u = crossing(&t, edge, (float)height);
                    if (u.x != line[n - 1].x || u.y != line[n - 1].y) line[n++] = u;
                }
                if (n > 1 && !om_build(&b, OM_L_CONTOURS, (om_feature){.type = 2, .kind = thick ? OM_K_MAJOR : OM_K_MINOR}, line, n, thick ? name : NULL)) s = OM_ERR_MEMORY;
            }
            for (size_t i = first; i < last; ++i) reached[all[i].to] = 0;
            first = last;
        }
    }
    free(v);
    free(all);
    free(next);
    free(reached);
    free(line);
    if (s == OM_ERR_MEMORY) { om_tile_drop(b.t); return s; }
    *tile = b.t;
    return s;
}
