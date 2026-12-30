/* Draws one square: rule by rule in the order of the style, each over all regions at once. */
#include "internal.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct spot { float x, y; } spot;
typedef struct pen {
    om_cover cover;
    spot *line;   size_t room;
    float scale, left, top;                                            /* from the units of the tile to pixels */
    float half, step;                                                  /* of the line: half its width, and the angle of a step in a round corner */
    int32_t cap;
} pen;

static void polygon(om_cover *c, const spot *p, int32_t n) {
    for (int32_t i = 0; i < n; ++i) om_cover_edge(c, p[i].x, p[i].y, p[(i + 1) % n].x, p[(i + 1) % n].y);
}

/* The points of a part in pixels, without those that hardly move. 0 if none of it, `pad` wider, is in the square. */
static size_t take(pen *p, const om_tile *t, const om_part *part, float pad, float near) {
    const om_unit *u = t->points + part->first;
    if (part->count > p->room) {
        spot *more = realloc(p->line, (size_t)part->count * 2 * sizeof *more);
        if (!more) return 0;
        p->line = more;
        p->room = (size_t)part->count * 2;
    }
    size_t n = 0;
    float left = INFINITY, right = -INFINITY, top = INFINITY, bottom = -INFINITY;
    for (uint32_t i = 0; i < part->count; ++i) {
        const spot s = {u[i].x * p->scale + p->left, u[i].y * p->scale + p->top};
        if (n && i + 1 < part->count && fabsf(s.x - p->line[n - 1].x) + fabsf(s.y - p->line[n - 1].y) < near) continue;
        if (s.x < left) left = s.x;
        if (s.x > right) right = s.x;
        if (s.y < top) top = s.y;
        if (s.y > bottom) bottom = s.y;
        p->line[n++] = s;
    }
    return right < -pad || bottom < -pad || left > p->cover.width + pad || top > p->cover.height + pad ? 0 : n;
}

static void area(pen *p, const om_tile *t, const om_feature *f) {
    for (uint32_t i = 0; i < f->count; ++i) {
        const size_t n = take(p, t, &t->parts[f->first + i], 0, .2f);
        for (size_t k = 0; k < n && n > 2; ++k) {
            const spot a = p->line[k], b = p->line[k + 1 < n ? k + 1 : 0];
            om_cover_edge(&p->cover, a.x, a.y, b.x, b.y);
        }
    }
}

/* A slice of the disc around `at`, from one rim point to another, turning the way all pieces of a line turn */
static void fan(pen *p, spot at, spot from, spot to, float angle) {
    spot v[34];
    int32_t n = 0;
    v[n++] = at;
    const int32_t steps = (int32_t)fminf(30, ceilf(angle / p->step));
    const float c = cosf(angle / steps), s = -sinf(angle / steps);
    spot r = from;
    for (int32_t i = 0; i < steps; ++i) {
        v[n++] = (spot){at.x + r.x, at.y + r.y};
        r = (spot){r.x * c - r.y * s, r.x * s + r.y * c};
    }
    v[n++] = (spot){at.x + to.x, at.y + to.y};
    polygon(&p->cover, v, n);
}

/* A piece of a line. Every part turns the same way, so that together they cover each pixel once. */
static void stroke(pen *p, const spot *v, size_t n, int32_t cap) {
    const float h = p->half, pad = h * 2 + 2, w = p->cover.width + pad, b = p->cover.height + pad;
    spot before = {0}, side_before = {0};
    bool begun = false;
    size_t last = n;
    while (last > 1 && v[last - 1].x == v[last - 2].x && v[last - 1].y == v[last - 2].y) --last;
    for (size_t i = 0; i + 1 < last; ++i) {
        spot a = v[i], z = v[i + 1];
        const float dx = z.x - a.x, dy = z.y - a.y, length = sqrtf(dx * dx + dy * dy);
        if (length == 0) continue;
        const spot d = {dx / length, dy / length}, side = {-d.y * h, d.x * h};
        const bool seen = !((a.x < -pad && z.x < -pad) || (a.y < -pad && z.y < -pad) || (a.x > w && z.x > w) || (a.y > b && z.y > b));
        if (seen && !begun && cap) {
            if (cap == 1 && h >= .6f) fan(p, a, (spot){-side.x, -side.y}, side, 3.14159265f);
            if (cap == 2) a = (spot){a.x - d.x * h, a.y - d.y * h};
        }
        if (seen && begun && h >= .6f) {
            const float cross = before.x * d.y - before.y * d.x, dot = before.x * d.x + before.y * d.y;
            if (fabsf(cross) > .02f || dot < 0) {
                const float angle = fabsf(atan2f(cross, dot));
                if (cross > 0) fan(p, a, (spot){-side.x, -side.y}, (spot){-side_before.x, -side_before.y}, angle);
                else fan(p, a, side_before, side, angle);
            }
        }
        if (seen && i + 2 == last && cap) {
            if (cap == 1 && h >= .6f) fan(p, z, side, (spot){-side.x, -side.y}, 3.14159265f);
            if (cap == 2) z = (spot){z.x + d.x * h, z.y + d.y * h};
        }
        if (seen) {
            const spot quad[4] = {{a.x + side.x, a.y + side.y}, {z.x + side.x, z.y + side.y}, {z.x - side.x, z.y - side.y}, {a.x - side.x, a.y - side.y}};
            polygon(&p->cover, quad, 4);
        }
        before = d;
        side_before = side;
        begun = true;
    }
}

static void dashed(pen *p, const spot *v, size_t n, const om_rule *r) {
    const float unit = p->half * 2, pad = p->half * 2 + 2;
    float left = r->dash[0] * unit;
    int32_t at = 0;
    for (size_t i = 0; i + 1 < n; ++i) {
        const float dx = v[i + 1].x - v[i].x, dy = v[i + 1].y - v[i].y, length = sqrtf(dx * dx + dy * dy);
        if (length == 0) continue;
        const bool far = (v[i].x < -pad && v[i + 1].x < -pad) || (v[i].y < -pad && v[i + 1].y < -pad) ||
            (v[i].x > p->cover.width + pad && v[i + 1].x > p->cover.width + pad) || (v[i].y > p->cover.height + pad && v[i + 1].y > p->cover.height + pad);
        if (far) continue;
        float on = 0;
        while (on < length) {
            const float to = fminf(length, on + left);
            if (!(at & 1)) {
                const spot piece[2] = {{v[i].x + dx * on / length, v[i].y + dy * on / length}, {v[i].x + dx * to / length, v[i].y + dy * to / length}};
                stroke(p, piece, 2, p->cap);
            }
            left -= to - on;
            on = to;
            if (left <= .001f) { at = (at + 1) % r->dashes; left = fmaxf(.05f, r->dash[at] * unit); }
        }
    }
}

om_status om_draw(om_map *map, om_square q, uint32_t *pixels, size_t stride, om_stop stop, void *with) {
    if (!map || !pixels || q.z < 0 || q.z > 24 || q.x < 0 || q.y < 0 || q.x >= 1 << q.z || q.y >= 1 << q.z || q.size < 1 || q.size > 4096 || stride < (size_t)q.size ||
        !(q.ratio > 0 && q.ratio < 16)) return OM_ERR_ARGUMENT;
    om_founds found;
    om_find(map, q.z, q.x, q.y, true, q.show, stop, with, &found);
    pen p = {0};
    if (found.status == OM_STOPPED || !om_cover_open(&p.cover, q.size, q.size)) {
        const om_status s = found.status == OM_STOPPED ? OM_STOPPED : OM_ERR_MEMORY;
        om_founds_drop(&found);
        return s;
    }
    for (int32_t y = 0; y < q.size; ++y) for (int32_t x = 0; x < q.size; ++x) pixels[(size_t)y * stride + x] = 0xff282725;
    om_status result = found.status;
    for (int32_t i = 0; i < OM_RULES; ++i) {
        const om_rule *r = &om_rules[i];
        if (i == OM_SHADING_RULE && q.show & OM_SHOW_SHADING) {
            if (stop && stop(with)) { result = OM_STOPPED; break; }
            const om_status s = om_shade(map, q, pixels, stride);
            if (s != OM_OK) result = s;
        }
        if (r->show && !(r->show & q.show)) continue;
        const bool world = i < OM_OVERVIEW_RULES;
        if (q.zoom < r->low || q.zoom >= r->high || (!world && q.z < OM_OVERVIEW_ONLY)) continue;
        const float opacity = r->alpha * om_stop_value(&r->opacity, q.zoom, 1), width = om_stop_value(&r->width, q.zoom, 1) * q.ratio;
        if (opacity <= .004f || (r->line && width <= .05f)) continue;
        if (stop && stop(with)) { result = OM_STOPPED; break; }
        /* A line thinner than a pixel stays visible, only paler. */
        p.half = width / 2;
        p.step = 2 * acosf(1 - fminf(.9f, .12f / fmaxf(.6f, p.half)));
        p.cap = r->cap;
        for (int32_t k = 0; k < found.count; ++k) {
            const om_tile *t = found.at[k].tile;
            if (found.at[k].overview != world || !t->layers[r->layer].count) continue;
            if (world && found.at[k].fine != (r->layer == OM_L_OVERVIEW_BOUNDARIES && q.z <= OM_FINE_BORDERS)) continue;
            const double across = q.size * pow(2, q.z - found.at[k].z);
            p.scale = (float)(across / 4096);
            p.left = (float)(found.at[k].x * across - (double)q.x * q.size) + r->shift * q.ratio;
            p.top = (float)(found.at[k].y * across - (double)q.y * q.size) + r->shift * q.ratio;
            const om_feature *f = t->features + t->layers[r->layer].first, *end = f + t->layers[r->layer].count;
            for (; f < end; ++f) {
                if (f->type != (r->line ? 2 : 3) && !(r->line && f->type == 3)) continue;
                if (!om_fits(r, f->kind, f->flags, f->level) || (r->outside && f->inside && q.z >= OM_OVERVIEW_ONLY)) continue;
                if (!r->line) { area(&p, t, f); continue; }
                for (uint32_t j = 0; j < f->count; ++j) {
                    const size_t n = take(&p, t, &t->parts[f->first + j], p.half * 2 + 2, .3f);
                    if (n < 2) continue;
                    if (r->dashes && p.half > .2f) dashed(&p, p.line, n, r); else stroke(&p, p.line, n, p.cap);
                }
            }
        }
        om_cover_paint(&p.cover, pixels, stride, r->color, opacity);
    }
    om_cover_close(&p.cover);
    free(p.line);
    om_founds_drop(&found);
    return result;
}
