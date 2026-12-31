/* Which names a view shows, and where. The classes come in the order of their importance; a name goes where nothing is yet. */
#include "internal.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 1500, LONGEST = 160, CELL = 64 };
typedef enum shape { POINT, LINE, SHIELD, SYMBOL } shape;
typedef struct class {
    int32_t layer;
    uint8_t kinds[4];                    /* none: every kind */
    shape shape;
    om_label_kind kind;
    float low, high, z0, size0, z1, size1, fade0, fade1;                /* fades out from fade0 to fade1, or in if fade1 is the smaller */
    uint32_t color;
    bool upper, dotted;
    float least, most;                   /* of the area of water; 0: any. Of a symbol: from which zoom on its name is there */
    uint32_t show;                       /* only when this is switched on */
    om_symbol symbol;
} class;

#define PLACE(kind, low, high, z0, s0, z1, s1, upper) {OM_L_PLACE_LABELS, {kind}, POINT, OM_LABEL_PLACE, low, high, z0, s0, z1, s1, high - 1, high, 0xdedef0, upper, false, 0, 0}
#define STOP(low, ...) {OM_L_PUBLIC_TRANSPORT, {__VA_ARGS__}, POINT, OM_LABEL_STOP, low, 99, 0, 10.5f, 1, 10.5f, 0, 0, 0xb4b1b9, false, true, 0, 0}
#define AREA(low, z1, s0, s1, least, most) {OM_L_WATER_POLYGONS_LABELS, {0}, POINT, OM_LABEL_WATER, low, 99, low, s0, z1, s1, 0, 0, 0x8b9aa8, false, false, least, most}
#define FLOW(low, z1, s0, s1, ...) {OM_L_WATER_LINES_LABELS, {__VA_ARGS__}, LINE, OM_LABEL_WATER, low, 99, low, s0, z1, s1, 0, 0, 0x8b9aa8, false, false, 0, 0}
#define STREET(...) {OM_L_STREET_LABELS, {__VA_ARGS__}, LINE, OM_LABEL_STREET, 12, 99, 12, 10, 15, 13, 0, 0, 0xdedef0, false, false, 0, 0}
#define MARK(low, small, large, named, kind, what, show) {OM_L_STATIONS, {kind}, SYMBOL, OM_LABEL_SYMBOL, low, 99, 11, small, 19, large, 0, 0, 0xd6d3d1, false, false, named, 0, show, what}
/* Shops, sights and services of a grade: each has a symbol of its own. "most" is the grade. */
#define POIS(grade, low, named) {OM_L_POIS, {0}, SYMBOL, OM_LABEL_SYMBOL, low, 99, 15, 15, 19, 24, 0, 0, 0xc9c5c2, false, false, named, grade, OM_SHOW_SHOPS | OM_SHOW_SIGHTS | OM_SHOW_SERVICES, 0}
#define ROUTE(low, ...) {OM_L_STREET_LABELS, {__VA_ARGS__}, SHIELD, OM_LABEL_SHIELD, low, 99, 10, 10, 18, 13, 0, 0, 0xffffff, false, false, 0, 0}
static const class classes[] = {
    PLACE(OM_K_CAPITAL, 4, 12, 5, 12, 10, 16, false), PLACE(OM_K_STATE_CAPITAL, 4, 14, 6, 11, 10, 15, false), PLACE(OM_K_CITY, 6, 14, 7, 11, 10, 14, false),
    ROUTE(10, OM_K_MOTORWAY), ROUTE(12, OM_K_TRUNK, OM_K_PRIMARY),
    PLACE(OM_K_TOWN, 7, 15, 8, 11, 12, 14, false), PLACE(OM_K_VILLAGE, 10, 16, 9, 11, 12, 14, false), PLACE(OM_K_SUBURB, 10, 15, 11, 11, 13, 14, true),
    PLACE(OM_K_HAMLET, 13, 18, 10, 11, 12, 14, true), PLACE(OM_K_QUARTER, 13, 16, 0, 13, 1, 13, true), PLACE(OM_K_NEIGHBOURHOOD, 14, 18, 0, 12, 1, 12, true),
    MARK(11, 14.5f, 25.6f, 15, OM_K_CAMP_SITE, OM_SYMBOL_CAMP, OM_SHOW_OUTDOOR), MARK(12, 14.5f, 25.6f, 15, OM_K_SHELTER, OM_SYMBOL_SHELTER, OM_SHOW_OUTDOOR),
    MARK(11, 14.5f, 27, 14, OM_K_FUEL, OM_SYMBOL_FUEL, OM_SHOW_FUEL), MARK(12, 14.5f, 27, 14, OM_K_CHARGING_STATION, OM_SYMBOL_CHARGING, OM_SHOW_FUEL),
    MARK(13, 14.5f, 25.6f, 15, OM_K_DRINKING_WATER, OM_SYMBOL_WATER, OM_SHOW_OUTDOOR), MARK(14, 14.5f, 25.6f, 15, OM_K_TOILETS, OM_SYMBOL_TOILETS, OM_SHOW_OUTDOOR),
    {OM_L_PUBLIC_TRANSPORT, {OM_K_AERODROME, 255}, POINT, OM_LABEL_STOP, 12, 99, 0, 11, 1, 11, 0, 0, 0xb4b1b9, false, true, 0, 0},
    STOP(13, OM_K_AERODROME), STOP(13, OM_K_STATION, OM_K_HALT),
    AREA(4, 10, 11, 14, 1e9f, 0), AREA(8, 12, 10, 13, 1e7f, 1e9f), AREA(11, 14, 10, 12, 1e5f, 1e7f), AREA(14, 17, 10, 12, 1, 1e5f),
    ROUTE(13, OM_K_SECONDARY),
    {OM_L_PUBLIC_LAND_LABELS, {0}, POINT, OM_LABEL_LAND, 11, 99, 11, 10.5f, 16, 12, 0, 0, 0x8fd19e, false, false, 0, 0, OM_SHOW_LANDS, 0},
    STREET(OM_K_TRUNK, OM_K_MOTORWAY), STREET(OM_K_PRIMARY), STREET(OM_K_SECONDARY), STREET(OM_K_TERTIARY), POIS(0, 15, 15.5f), STREET(OM_K_UNCLASSIFIED, OM_K_RESIDENTIAL, OM_K_LIVING_STREET),
    STREET(OM_K_PEDESTRIAN, OM_K_TRACK), {OM_L_STREETS_POLYGONS_LABELS, {OM_K_PEDESTRIAN}, POINT, OM_LABEL_STREET, 14, 99, 14, 10, 17, 12, 0, 0, 0xdedef0, false, false, 0, 0},
    FLOW(12, 15, 10, 12, OM_K_RIVER, OM_K_CANAL), FLOW(14, 17, 9, 11, OM_K_STREAM, OM_K_DITCH),
    STOP(15, OM_K_TRAM_STOP), POIS(1, 16, 16.75f), STOP(16, OM_K_BUS_STOP), POIS(2, 17, 17.5f),
    {OM_L_OVERVIEW_LABELS, {OM_K_COUNTRY}, POINT, OM_LABEL_REGION, 0, 99, 3, 9, 6, 13, 0, 0, 0xb5b5c6, true, false, 0, 0},
    {OM_L_OVERVIEW_PLACES, {0}, POINT, OM_LABEL_PLACE, 0, 99, 3, 13, 8, 16, 0, 0, 0xdedef0, false, true, 0, 0},
    {OM_L_OVERVIEW_LABELS, {OM_K_STATE}, POINT, OM_LABEL_REGION, 3.4f, 99, 3, 9, 6, 13, 0, 0, 0xb5b5c6, true, false, 0, 0},
    {OM_L_CONTOURS, {OM_K_MAJOR}, LINE, OM_LABEL_HEIGHT, 12, 99, 12, 10, 16, 10.5f, 0, 0, 0xc9b79a, false, false, 0, 0, OM_SHOW_CONTOURS, 0},
    {OM_L_ADDRESSES, {0}, POINT, OM_LABEL_NUMBER, 17, 99, 17, 9, 19, 11, 0, 0, 0x8d8a86, false, false, 0, 0},
};

typedef struct box { float left, top, right, bottom; int32_t next; } box;
typedef struct candidate { const om_tile *tile; const om_feature *f; double x, y, unit; } candidate;     /* where the tile begins and what a unit of it is, from the middle of the view */
struct om_labels {
    om_label *all;  int32_t count;
    size_t *texts;  uint32_t *hashes;
    char *text;     size_t text_size, text_room;
};
typedef struct maker {
    om_labels *out;
    float width, height, zoom, text;     /* text: how much larger than usual names are */
    double scale;                        /* of the world, in units of the style */
    om_point center;
    int32_t columns, rows, *cells;
    box *boxes;     int32_t box_count, box_room;
    om_measure measure;
    void *with;
    struct { float x, y; } *line;   size_t line_room;
    bool failed;
} maker;

static bool taken(const maker *m, const box *b) {
    const int32_t left = (int32_t)fmaxf(0, floorf((b->left + m->width / 2) / CELL)), right = (int32_t)fminf((float)m->columns - 1, floorf((b->right + m->width / 2) / CELL));
    const int32_t top = (int32_t)fmaxf(0, floorf((b->top + m->height / 2) / CELL)), bottom = (int32_t)fminf((float)m->rows - 1, floorf((b->bottom + m->height / 2) / CELL));
    for (int32_t y = top; y <= bottom; ++y) for (int32_t x = left; x <= right; ++x)
        for (int32_t i = m->cells[y * m->columns + x]; i >= 0; i = m->boxes[i].next) {
            const box *o = &m->boxes[i];
            if (b->left < o->right && o->left < b->right && b->top < o->bottom && o->top < b->bottom) return true;
        }
    return false;
}
static void occupy(maker *m, const box *b) {
    const int32_t left = (int32_t)fmaxf(0, floorf((b->left + m->width / 2) / CELL)), right = (int32_t)fminf((float)m->columns - 1, floorf((b->right + m->width / 2) / CELL));
    const int32_t top = (int32_t)fmaxf(0, floorf((b->top + m->height / 2) / CELL)), bottom = (int32_t)fminf((float)m->rows - 1, floorf((b->bottom + m->height / 2) / CELL));
    for (int32_t y = top; y <= bottom; ++y) for (int32_t x = left; x <= right; ++x) {
        if (m->box_count == m->box_room) {
            const int32_t room = m->box_room * 2 + 1024;
            box *more = realloc(m->boxes, (size_t)room * sizeof *more);
            if (!more) { m->failed = true; return; }
            m->boxes = more;
            m->box_room = room;
        }
        box *n = &m->boxes[m->box_count];
        *n = *b;
        n->next = m->cells[y * m->columns + x];
        m->cells[y * m->columns + x] = m->box_count++;
    }
}
static bool outside(const maker *m, float x, float y) { return fabsf(x) > m->width / 2 || fabsf(y) > m->height / 2; }

static uint32_t hash_of(const char *s) { uint32_t h = 2166136261u; for (; *s; ++s) h = (h ^ (uint8_t)*s) * 16777619u; return h; }
/* Whether the same name stands close by. The two halves of a street and the tiles of a town all have one. */
static bool repeated(const maker *m, uint32_t hash, const om_label *l, float x, float y, float distance) {
    for (int32_t i = 0; i < m->out->count; ++i) {
        const om_label *o = &m->out->all[i];
        if (m->out->hashes[i] != hash || o->kind != l->kind) continue;
        if (hypot((o->at.x - m->center.x) * m->scale - x, (o->at.y - m->center.y) * m->scale - y) < distance) return true;
    }
    return false;
}
static void put(maker *m, om_label *l, uint32_t hash, float x, float y) {
    om_labels *o = m->out;
    const size_t n = strlen(l->text) + 1;
    if (o->text_size + n > o->text_room) {
        const size_t room = o->text_room * 2 + 16384;
        char *more = realloc(o->text, room);
        if (!more) { m->failed = true; return; }
        o->text = more;
        o->text_room = room;
    }
    memcpy(o->text + o->text_size, l->text, n);
    o->texts[o->count] = o->text_size;
    o->hashes[o->count] = hash;
    o->text_size += n;
    l->at = (om_point){m->center.x + x / m->scale, m->center.y + y / m->scale};
    o->all[o->count++] = *l;
}

static void at_point(maker *m, const class *c, const candidate *k, om_label l) {
    const om_unit u = k->tile->points[k->tile->parts[k->f->first].first];
    const float x = (float)(k->x + u.x * k->unit), y = (float)(k->y + u.y * k->unit);
    if (u.x < 0 || u.y < 0 || u.x >= 4096 || u.y >= 4096 || outside(m, x, y)) return;       /* the tile next to it has it too */
    const uint32_t hash = hash_of(l.text);
    if (repeated(m, hash, &l, x, y, c->kind == OM_LABEL_NUMBER ? 12.0f : c->kind == OM_LABEL_LAND ? 240.0f : 60.0f)) return;
    const box spot = {x - 3, y - 3, x + 3, y + 3, 0};
    if (taken(m, &spot)) return;
    m->measure(m->with, &l, &l.width, &l.height);
    const float w = l.width / 2, h = l.height / 2, gap = c->kind == OM_LABEL_NUMBER ? 1.0f : 3.0f;
    const struct { float x, y; } sides[] = {{x + w + 5, y}, {x - w - 5, y}, {x, y - h - 4}, {x, y + h + 4}};
    const int32_t first = c->kind == OM_LABEL_STOP ? 3 : 0;
    for (int32_t i = 0; i < (c->dotted ? 4 : 1); ++i) {
        const float ax = c->dotted ? sides[(i + first) & 3].x : x, ay = c->dotted ? sides[(i + first) & 3].y : y;
        const box b = {ax - w - gap, ay - h - gap / 2, ax + w + gap, ay + h + gap / 2, 0};
        if (taken(m, &b)) continue;
        occupy(m, &b);
        if (c->dotted) {
            occupy(m, &spot);
            l.dotted = true;
            l.dot = (om_point){m->center.x + x / m->scale, m->center.y + y / m->scale};
        }
        put(m, &l, hash, ax, ay);
        return;
    }
}

/* A symbol, and beneath it the name if there is room */
static void at_symbol(maker *m, const class *c, const candidate *k, om_label l) {
    const om_unit u = k->tile->points[k->tile->parts[k->f->first].first];
    const float x = (float)(k->x + u.x * k->unit), y = (float)(k->y + u.y * k->unit), r = l.size / 2;
    if (outside(m, x, y)) return;
    const box b = {x - r, y - r, x + r, y + r, 0};
    const bool poi = c->layer == OM_L_POIS;
    const float a = poi ? r * 1.5f : r;                                /* not shoulder to shoulder */
    if (taken(m, &(box){x - a, y - a, x + a, y + a, 0})) return;                                          /* also when a region next to it has the same place */
    occupy(m, &b);
    l.symbol = poi ? (om_symbol)(k->f->kind - 1) : c->symbol;
    l.width = l.height = l.size;
    const char *name = l.text;
    put(m, &l, 0, x, y);
    if (!name || !*name || m->zoom < c->least || m->failed || m->out->count >= MOST) return;
    l = (om_label){.kind = OM_LABEL_SYMBOL_NAME, .color = c->color, .opacity = 1, .size = 10.5f * m->text, .text = name};
    m->measure(m->with, &l, &l.width, &l.height);
    const float w = l.width / 2 + 2, top = y + r + 1;
    const box under = {x - w, top, x + w, top + l.height, 0};
    if (taken(m, &under)) return;
    occupy(m, &under);
    put(m, &l, hash_of(name), x, top + l.height / 2);
}

/* Along a line: in its middle and then every so often, where it is straight enough */
static void on_line(maker *m, const class *c, const candidate *k, om_label l) {
    const uint32_t hash = hash_of(l.text);
    bool measured = false;
    for (uint32_t part = 0; part < k->f->count; ++part) {
        const om_part p = k->tile->parts[k->f->first + part];
        const om_unit *u = k->tile->points + p.first;
        if (p.count < 2) continue;
        if (p.count > m->line_room) {
            void *more = realloc(m->line, (size_t)p.count * 2 * sizeof *m->line);
            if (!more) { m->failed = true; return; }
            m->line = more;
            m->line_room = (size_t)p.count * 2;
        }
        float length = 0, left = INFINITY, right = -INFINITY, top = INFINITY, bottom = -INFINITY;
        for (uint32_t i = 0; i < p.count; ++i) {
            const float x = (float)(k->x + u[i].x * k->unit), y = (float)(k->y + u[i].y * k->unit);
            if (i) length += hypotf(x - m->line[i - 1].x, y - m->line[i - 1].y);
            left = fminf(left, x); right = fmaxf(right, x); top = fminf(top, y); bottom = fmaxf(bottom, y);
            m->line[i].x = x;
            m->line[i].y = y;
        }
        if (left > m->width / 2 || right < -m->width / 2 || top > m->height / 2 || bottom < -m->height / 2) continue;
        const bool shield = c->shape == SHIELD;
        if (length < (shield ? 20 : l.size * 2)) continue;
        if (!measured) { m->measure(m->with, &l, &l.width, &l.height); measured = true; }
        const float w = shield ? 0 : l.width + 4, every = (shield ? 320 : 250) + l.width;
        if (length < w) continue;
        const int32_t many = (int32_t)((length - w) / 2 / every);
        for (int32_t turn = 0; turn <= many * 2; ++turn) {
            const float middle = length / 2 + (float)((turn + 1) / 2) * (turn & 1 ? every : -every);
            /* Where the text would begin, and where it would end */
            float gone = 0, ax = 0, ay = 0, bx = 0, by = 0;
            uint32_t from = 0, to = 0;
            for (uint32_t i = 1; i < p.count && !to; ++i) {
                const float dx = m->line[i].x - m->line[i - 1].x, dy = m->line[i].y - m->line[i - 1].y, d = hypotf(dx, dy);
                if (d == 0) continue;
                if (!from && gone + d >= middle - w / 2) { const float t = (middle - w / 2 - gone) / d; ax = m->line[i - 1].x + dx * t; ay = m->line[i - 1].y + dy * t; from = i; }
                if (from && (gone + d >= middle + w / 2 || i + 1 == p.count)) { const float t = fminf(1, (middle + w / 2 - gone) / d); bx = m->line[i - 1].x + dx * t; by = m->line[i - 1].y + dy * t; to = i; }
                gone += d;
            }
            if (!to) continue;
            const float x = (ax + bx) / 2, y = (ay + by) / 2, across = hypotf(bx - ax, by - ay);
            if (outside(m, x, y)) continue;
            if (!shield) {
                if (across < w * .94f) continue;
                bool straight = true;
                for (uint32_t i = from; i < to && straight; ++i)
                    straight = fabsf((m->line[i].x - ax) * (by - ay) - (m->line[i].y - ay) * (bx - ax)) / across < l.size * .4f;
                if (!straight) continue;
                l.angle = atan2f(by - ay, bx - ax) * 57.29578f;
                if (l.angle > 90) l.angle -= 180;
                if (l.angle <= -90) l.angle += 180;
            }
            if (repeated(m, hash, &l, x, y, shield ? 200.0f : 220.0f)) continue;
            /* Small boxes along the text stand for the slanted one. */
            box around[24];
            const float h = l.height / 2 + (shield ? 3 : 1);
            int32_t n = shield ? 1 : (int32_t)ceilf(w / (h * 1.6f));
            n = n < 1 ? 1 : n > 24 ? 24 : n;
            bool room = true;
            for (int32_t i = 0; i < n && room; ++i) {
                const float t = n == 1 ? .5f : h / w + (1 - 2 * h / w) * (float)i / (float)(n - 1), cx = ax + (bx - ax) * t, cy = ay + (by - ay) * t;
                const float hw = shield ? l.width / 2 + 3 : h;
                around[i] = (box){cx - hw, cy - h, cx + hw, cy + h, 0};
                room = !taken(m, &around[i]);
            }
            if (!room) continue;
            for (int32_t i = 0; i < n; ++i) occupy(m, &around[i]);
            put(m, &l, hash, x, y);
            if (m->failed || m->out->count >= MOST) return;
        }
    }
}

/* "I 74\nUS 51": the first one, and what sign it belongs on */
static bool route(const char *ref, char *text, om_label *l) {
    size_t n = strcspn(ref, "\n;");
    if (n < 1 || n > 14) return false;
    memcpy(text, ref, n);
    text[n] = 0;
    static const struct { const char *start; om_shield shield; uint32_t color; } networks[] =
        {{"I ", OM_SHIELD_INTERSTATE, 0xffffff}, {"US ", OM_SHIELD_US, 0x111111}, {"IL ", OM_SHIELD_STATE, 0x111111}, {"MEX ", OM_SHIELD_MEX, 0x111111}};
    l->color = 0x111111;
    for (int32_t i = 0; i < 4; ++i) {
        const size_t length = strlen(networks[i].start);
        if (strncmp(text, networks[i].start, length) || strchr(text + length, ' ') || !text[length]) continue;
        memmove(text, text + length, n - length + 1);
        l->shield = networks[i].shield;
        l->color = networks[i].color;
        break;
    }
    return true;
}

static int by_amount(const void *a, const void *b) {
    const candidate *p = a, *q = b;
    if (p->f->amount != q->f->amount) return p->f->amount > q->f->amount ? -1 : 1;
    return p < q ? -1 : p > q;
}
static bool wants(const class *c, const om_feature *f, bool regions, uint32_t show) {
    if (c->layer == OM_L_POIS) return f->level == (uint8_t)c->most && om_symbol_layer((om_symbol)(f->kind - 1)) & show;
    if (c->kinds[0]) {
        bool ok = false;
        for (int32_t i = 0; i < 4 && c->kinds[i] && c->kinds[i] != 255; ++i) ok |= c->kinds[i] == f->kind;
        if (!ok) return false;
        if (c->kinds[1] == 255 && !f->airport) return false;
    }
    if (c->shape == SYMBOL) return true;                               /* "least" is a zoom there */
    if (c->least && f->amount <= c->least) return false;
    if (c->most && f->amount > c->most) return false;
    return !(regions && c->layer == OM_L_OVERVIEW_PLACES && f->inside);
}

static void place_all(maker *m, uint32_t show, const om_founds *founds, const int32_t (*where)[2], int32_t tiles, int32_t z, om_stop stop, void *with, bool *stopped) {
    size_t room = 4096;
    candidate *all = malloc(room * sizeof *all);
    if (!all) { m->failed = true; return; }
    for (size_t ci = 0; ci < sizeof classes / sizeof *classes && !m->failed && m->out->count < MOST; ++ci) {
        const class *c = &classes[ci];
        if (m->zoom < c->low || m->zoom >= c->high || (c->show && !(c->show & show))) continue;
        if (stop && stop(with)) { *stopped = true; break; }
        size_t n = 0;
        for (int32_t t = 0; t < tiles; ++t) for (int32_t i = 0; i < founds[t].count; ++i) {
            const om_found *f = &founds[t].at[i];
            if (!f->tile->layers[c->layer].count) continue;
            const int32_t deeper = z - f->z;
            const double across = m->scale / (double)(1 << f->z);
            const double left = ((double)(where[t][0] >> deeper) - m->center.x * (1 << f->z)) * across, top = ((double)(where[t][1] >> deeper) - m->center.y * (1 << f->z)) * across;
            if (deeper) {                                              /* the overview, whose tile lies under several squares */
                bool seen = false;
                for (int32_t o = 0; o < t && !seen; ++o) seen = where[o][0] >> deeper == where[t][0] >> deeper && where[o][1] >> deeper == where[t][1] >> deeper;
                if (seen) continue;
            }
            const om_feature *first = f->tile->features + f->tile->layers[c->layer].first;
            for (uint32_t k = 0; k < f->tile->layers[c->layer].count; ++k) {
                if (!wants(c, &first[k], z >= OM_OVERVIEW_ONLY, show) || (c->shape != SYMBOL && (c->shape == SHIELD ? first[k].ref : first[k].name) < 0)) continue;
                if (n == room) {
                    candidate *more = realloc(all, (room *= 2) * sizeof *all);
                    if (!more) { m->failed = true; free(all); return; }
                    all = more;
                }
                all[n++] = (candidate){f->tile, &first[k], left, top, across / 4096};
            }
        }
        /* The rank of a town in the overview counts the other way. */
        if (c->layer == OM_L_OVERVIEW_PLACES) {
            size_t kept = 0;
            for (int32_t rank = 0; rank < 16; ++rank) for (size_t i = kept; i < n; ++i) if ((int32_t)all[i].f->amount == rank) { const candidate t = all[i]; all[i] = all[kept]; all[kept++] = t; }
            n = kept;
        } else if (c->shape == POINT) qsort(all, n, sizeof *all, by_amount);
        for (size_t i = 0; i < n && !m->failed && m->out->count < MOST; ++i) {
            const candidate *k = &all[i];
            char text[16];
            om_label l = {.kind = c->kind, .color = c->color, .upper = c->upper, .opacity = 1};
            l.text = c->shape == SYMBOL && k->f->name < 0 ? "" : k->tile->text + (c->shape == SHIELD ? k->f->ref : k->f->name);
            if (c->shape == SHIELD) { if (!route(l.text, text, &l)) continue; l.text = text; }
            if (c->shape == SHIELD && strlen(text) > 5 && m->zoom < 13.5f) continue;      /* long ones would cover a city */
            if (strlen(l.text) > LONGEST || (!*l.text && c->shape != SYMBOL)) continue;
            const float t = fmaxf(0, fminf(1, (m->zoom - c->z0) / (c->z1 - c->z0)));
            l.size = c->size0 + (c->size1 - c->size0) * t;
            if (c->layer == OM_L_OVERVIEW_PLACES) {
                l.size -= fminf(6, k->f->amount);
                if (l.size < 9) continue;
                l.size = fmaxf(l.size, 10.5f);
            }
            if (c->shape != SYMBOL) l.size *= m->text;
            if (c->fade1) l.opacity = fmaxf(0, fminf(1, (c->fade1 - m->zoom) / (c->fade1 - c->fade0)));
            if (l.opacity < .05f) continue;
            if (c->shape == SYMBOL) at_symbol(m, c, k, l); else if (c->shape == POINT) at_point(m, c, k, l); else on_line(m, c, k, l);
        }
    }
    free(all);
}

om_status om_place_labels(om_map *map, om_view v, om_measure measure, void *measure_with, om_stop stop, void *stop_with, om_labels **labels) {
    if (!labels) return OM_ERR_ARGUMENT;
    *labels = NULL;
    if (!map || !measure || !(v.width > 0 && v.width <= 16384 && v.height > 0 && v.height <= 16384) || !(v.zoom >= 0 && v.zoom <= 24) || !(fabs(v.center.x) <= 8 && fabs(v.center.y) <= 8) || !(v.text == 0 || (v.text >= .5f && v.text <= 3))) return OM_ERR_ARGUMENT;
    maker m = {.width = v.width, .height = v.height, .zoom = (float)v.zoom, .text = v.text ? v.text : 1, .scale = 512 * pow(2, v.zoom), .center = v.center, .measure = measure, .with = measure_with};
    m.columns = (int32_t)ceilf(v.width / CELL);
    m.rows = (int32_t)ceilf(v.height / CELL);
    m.cells = malloc((size_t)m.columns * m.rows * sizeof *m.cells);
    m.out = calloc(1, sizeof *m.out);
    /* The overview names countries only from level 2 on. */
    const int32_t z = v.zoom >= OM_DEEPEST ? OM_DEEPEST : v.zoom < 2 ? 2 : (int32_t)v.zoom, across = 1 << z;
    const double w = v.width / 2 / m.scale, h = v.height / 2 / m.scale;
    const int32_t left = (int32_t)floor((v.center.x - w) * across), right = (int32_t)floor((v.center.x + w) * across);
    const int32_t top = (int32_t)fmax(0, floor((v.center.y - h) * across)), bottom = (int32_t)fmin(across - 1, floor((v.center.y + h) * across));
    const int64_t tiles = bottom < top ? 0 : (int64_t)(right - left + 1) * (bottom - top + 1);
    om_founds *founds = tiles > 0 && tiles < 4096 ? calloc((size_t)tiles, sizeof *founds) : NULL;
    int32_t (*where)[2] = tiles > 0 && tiles < 4096 ? malloc((size_t)tiles * sizeof *where) : NULL;
    if (m.out) {
        m.out->all = malloc(MOST * sizeof *m.out->all);
        m.out->texts = malloc(MOST * sizeof *m.out->texts);
        m.out->hashes = malloc(MOST * sizeof *m.out->hashes);
    }
    om_status s = OM_OK;
    bool stopped = false;
    if (!m.cells || !m.out || !m.out->all || !m.out->texts || !m.out->hashes || (tiles && (!founds || !where))) s = OM_ERR_MEMORY;
    if (s == OM_OK && tiles) {
        for (int32_t i = 0; i < m.columns * m.rows; ++i) m.cells[i] = -1;
        int32_t n = 0;
        for (int32_t y = top; y <= bottom && !stopped; ++y) for (int32_t x = left; x <= right && !stopped; ++x) {
            where[n][0] = x;
            where[n][1] = y;
            om_find(map, z, ((x % across) + across) % across, y, false, v.show, stop, stop_with, &founds[n]);
            stopped = founds[n].status == OM_STOPPED;
            if (founds[n].status != OM_OK && !stopped) s = founds[n].status;
            ++n;
        }
        if (!stopped) place_all(&m, v.show, founds, where, n, z, stop, stop_with, &stopped);
        for (int32_t i = 0; i < n; ++i) om_founds_drop(&founds[i]);
        for (int32_t i = 0; i < m.out->count; ++i) m.out->all[i].text = m.out->text + m.out->texts[i];
    }
    free(founds);
    free(where);
    free(m.cells);
    free(m.boxes);
    free(m.line);
    if (stopped) s = OM_STOPPED;
    if (m.failed) s = OM_ERR_MEMORY;
    if (s == OM_STOPPED || s == OM_ERR_MEMORY) { om_labels_close(m.out); return s; }
    *labels = m.out;
    return s;
}
int32_t om_label_count(const om_labels *l) { return l ? l->count : 0; }
const om_label *om_label_at(const om_labels *l, int32_t i) { return l && i >= 0 && i < l->count ? &l->all[i] : NULL; }
void om_labels_close(om_labels *l) {
    if (!l) return;
    free(l->all);
    free(l->texts);
    free(l->hashes);
    free(l->text);
    free(l);
}
