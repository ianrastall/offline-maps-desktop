/* Makes the index by which a map is searched: search.sqlite, in the form that Offline Maps makes and reads as well (schema 4).
   Points come first, and then streets and waters, whose pieces are put together by name and nearest town. */
#include "internal.h"
#include "pbf.h"
#include <icu.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <winsqlite/winsqlite3.h>

typedef enum kind { PLACE, STREET, POI, TRANSIT, WATER, KINDS } kind;
static const char *const kind_names[] = {"place", "street", "poi", "transit", "water"};
typedef struct entry {
    int32_t name, alt, ref, category;                                  /* text, or -1 */
    kind kind;
    uint8_t tier;
    int32_t town;                                                      /* of streets and waters: the nearest, or -1 */
    int64_t people;
    double lon, lat;
} entry;
typedef struct town { int32_t x, y, name; double lon, lat; int32_t turn; } town;
typedef struct list { entry *all; size_t count, room; } list;
typedef struct value { slice text; double amount; } value;
typedef struct maker {
    char *text;            size_t text_size, text_room;
    int32_t *kept;         size_t kept_count, kept_room;               /* a table of the texts: each only once */
    list points, pieces;
    int32_t *seen;         size_t seen_count, seen_room;               /* a table of the points */
    town *towns;           size_t town_count, town_room;
    value *values;         size_t value_count, value_room;
    slice *keys;           size_t key_count, key_room;
    bool failed;                                                       /* no memory */
    UCaseMap *rules;
} maker;

static bool grow(void **p, size_t count, size_t *room, size_t each) {
    if (count < *room) return true;
    const size_t n = *room * 2 + 1024;
    void *q = realloc(*p, n * each);
    if (!q) return false;
    *p = q;
    *room = n;
    return true;
}
static uint64_t hash(const void *data, size_t n, uint64_t h) {
    for (const uint8_t *p = data, *end = p + n; p < end; ++p) h = (h ^ *p) * 1099511628211u;
    return h ^ h >> 29;
}
static uint64_t text_hash(const uint8_t *p, size_t n) { return hash(p, n, 14695981039346656037u); }

/* The same text has the same number. */
static int32_t keep(maker *m, slice s) {
    if (m->kept_count * 2 >= m->kept_room) {
        const size_t room = m->kept_room ? m->kept_room * 2 : 4096;
        int32_t *table = malloc(room * sizeof *table);
        if (!table) { m->failed = true; return -1; }
        memset(table, -1, room * sizeof *table);
        for (size_t i = 0; i < m->kept_room; ++i) {
            if (m->kept[i] < 0) continue;
            const char *t = m->text + m->kept[i];
            size_t at = text_hash((const uint8_t *)t, strlen(t)) & (room - 1);
            while (table[at] >= 0) at = (at + 1) & (room - 1);
            table[at] = m->kept[i];
        }
        free(m->kept);
        m->kept = table;
        m->kept_room = room;
    }
    if (memchr(s.p, 0, s.n)) s.n = (size_t)((const uint8_t *)memchr(s.p, 0, s.n) - s.p);
    size_t at = text_hash(s.p, s.n) & (m->kept_room - 1);
    for (; m->kept[at] >= 0; at = (at + 1) & (m->kept_room - 1)) {
        const char *t = m->text + m->kept[at];
        if (!strncmp(t, (const char *)s.p, s.n) && !t[s.n]) return m->kept[at];
    }
    while (m->text_size + s.n + 1 > m->text_room) if (m->text_size > 1u << 30 || !grow((void **)&m->text, m->text_room, &m->text_room, 1)) { m->failed = true; return -1; }
    memcpy(m->text + m->text_size, s.p, s.n);
    m->text[m->text_size + s.n] = 0;
    m->kept[at] = (int32_t)m->text_size;
    ++m->kept_count;
    m->text_size += s.n + 1;
    return m->kept[at];
}
static bool add(maker *m, list *l, entry e) {
    if (!grow((void **)&l->all, l->count, &l->room, sizeof *l->all)) { m->failed = true; return false; }
    l->all[l->count++] = e;
    return true;
}

/* A point is the same as another if kind and name are, and it is within a thousandth of a degree. */
static bool same_name(const maker *m, const char *a, const char *b) {
    char x[2048], y[2048];
    if (!strcmp(a, b)) return true;
    om_lower(m->rules, a, strlen(a), x, sizeof x);
    om_lower(m->rules, b, strlen(b), y, sizeof y);
    return *x && !strcmp(x, y);
}
static uint64_t point_hash(const maker *m, const entry *e) {
    const int32_t at[3] = {(int32_t)floor(e->lon * 1000), (int32_t)floor(e->lat * 1000), (int32_t)e->kind};
    char low[2048];
    const char *s = m->text + e->name;
    om_lower(m->rules, s, strlen(s), low, sizeof low);
    return hash(low, strlen(low), hash(at, sizeof at, 14695981039346656037u));
}
static void add_point(maker *m, entry e) {
    if (m->failed) return;
    if (m->seen_count * 2 >= m->seen_room) {
        const size_t room = m->seen_room ? m->seen_room * 2 : 4096;
        int32_t *table = malloc(room * sizeof *table);
        if (!table) { m->failed = true; return; }
        memset(table, -1, room * sizeof *table);
        for (size_t i = 0; i < m->points.count; ++i) {
            size_t at = point_hash(m, &m->points.all[i]) & (room - 1);
            while (table[at] >= 0) at = (at + 1) & (room - 1);
            table[at] = (int32_t)i;
        }
        free(m->seen);
        m->seen = table;
        m->seen_room = room;
    }
    size_t at = point_hash(m, &e) & (m->seen_room - 1);
    for (; m->seen[at] >= 0; at = (at + 1) & (m->seen_room - 1)) {
        const entry *o = &m->points.all[m->seen[at]];
        if (o->kind == e.kind && floor(o->lon * 1000) == floor(e.lon * 1000) && floor(o->lat * 1000) == floor(e.lat * 1000) && same_name(m, m->text + o->name, m->text + e.name)) return;
    }
    m->seen[at] = (int32_t)m->points.count;
    ++m->seen_count;
    add(m, &m->points, e);
}

/* ---- What is in a tile ---- */
static slice trimmed(slice s) {
    for (int32_t i = 0; i < (int32_t)s.n;) {
        const int32_t was = i;
        UChar32 c;
        U8_NEXT(s.p, i, (int32_t)s.n, c);
        if (c < 0 || !u_isUWhiteSpace(c)) { s.p += was; s.n -= (size_t)was; break; }
        if (i == (int32_t)s.n) return (slice){s.p, 0};
    }
    for (int32_t i = (int32_t)s.n; i > 0;) {
        const int32_t was = i;
        UChar32 c;
        U8_PREV(s.p, 0, i, c);
        if (c < 0 || !u_isUWhiteSpace(c)) { s.n = (size_t)was; break; }
    }
    return s;
}
static bool one_of(slice s, const char *const *all, size_t count) {
    for (size_t i = 0; i < count; ++i) if (is(s, all[i])) return true;
    return false;
}
#define ONE_OF(s, ...) one_of(s, (const char *const[]){__VA_ARGS__}, sizeof (const char *const[]){__VA_ARGS__} / sizeof(char *))
static int32_t place_tier(slice k) {
    return ONE_OF(k, "capital", "state_capital", "city") ? 0 : is(k, "town") ? 1 : is(k, "village") ? 2 : ONE_OF(k, "hamlet", "suburb") ? 3 :
        ONE_OF(k, "neighbourhood", "quarter", "locality", "island") ? 4 : ONE_OF(k, "isolated_dwelling", "farm") ? 5 : -1;
}
static uint8_t street_tier(slice k) {
    return ONE_OF(k, "motorway", "trunk", "primary") ? 3 : ONE_OF(k, "secondary", "tertiary", "motorway_link", "trunk_link", "primary_link") ? 4 : 5;
}
/* The point that stands for a shape: the first, or of a line the one in the middle. Only the first part counts. */
static bool middle(reader g, bool line, int32_t *x, int32_t *y) {
    for (int32_t turn = 0, count = 0, wanted = 0;; ++turn, wanted = line ? count / 2 : 0, count = 0) {
        uint32_t px = 0, py = 0;
        bool any = false, done = false;
        for (reader r = g; more(&r) && !done;) {
            const uint32_t command = number(&r), n = command >> 3, op = command & 7;
            if (op == 7 || (op == 1 && any)) break;
            if ((op != 1 && op != 2) || n > (size_t)(r.end - r.p)) return false;
            for (uint32_t i = 0; i < n && !done; ++i) {
                px += delta(&r);
                py += delta(&r);
                if (r.bad) return false;
                any = true;
                if (turn && count == wanted) { *x = (int32_t)px; *y = (int32_t)py; done = true; }
                ++count;
            }
        }
        if (!count) return false;
        if (turn) return done;
    }
}
typedef enum layer { L_PLACES, L_STREETS, L_POIS, L_TRANSIT, L_AREAS, L_LINES, LAYERS } layer;
static const char *const layer_names[] = {"place_labels", "street_labels", "pois", "public_transport", "water_polygons_labels", "water_lines_labels"};

static bool read_layer(maker *m, reader layer_in, layer which, int32_t zoom, uint32_t tx, uint32_t ty) {
    static const char *const poi_keys[] = {"amenity", "emergency", "shop", "tourism", "leisure", "historic", "man_made", "information"};
    uint32_t extent = 4096;
    m->value_count = m->key_count = 0;
    for (reader r = layer_in; more(&r);) {
        const uint32_t tag = number(&r);
        if (tag == 26) {
            const slice s = words(&r);
            if (!grow((void **)&m->keys, m->key_count, &m->key_room, sizeof *m->keys)) { m->failed = true; return false; }
            m->keys[m->key_count++] = s;
        } else if (tag == 34) {
            value w = {{0}, 0};
            reader v = child(&r);
            while (more(&v)) {
                const uint32_t t = number(&v);
                if (t == 10) w.text = words(&v);
                else if (t == 21 && v.end - v.p >= 4) { float f; memcpy(&f, v.p, 4); w.amount = f; v.p += 4; }
                else if (t == 25 && v.end - v.p >= 8) { memcpy(&w.amount, v.p, 8); v.p += 8; }
                else if (t == 32) w.amount = (double)(int64_t)number64(&v);
                else if (t == 40) w.amount = (double)number64(&v);
                else if (t == 48) { const uint64_t n = number64(&v); w.amount = (double)(int64_t)(n >> 1 ^ (0ull - (n & 1))); }
                else skip(&v, t);
            }
            if (v.bad) return false;
            if (!grow((void **)&m->values, m->value_count, &m->value_room, sizeof *m->values)) { m->failed = true; return false; }
            m->values[m->value_count++] = w;
        } else if (tag == 40) extent = number(&r);
        else skip(&r, tag);
        if (r.bad) return false;
    }
    if (extent < 1 || extent > 65536) return false;
    for (reader r = layer_in; more(&r) && !m->failed;) {
        const uint32_t tag = number(&r);
        if (tag != 18) { skip(&r, tag); continue; }
        reader f = child(&r), shape = {0};
        uint32_t type = 0;
        slice name = {0}, english = {0}, ref = {0}, what = {0}, poi[8] = {{0}};
        double people = 0;
        while (more(&f)) {
            const uint32_t field = number(&f);
            if (field == 18) {
                reader tags = child(&f);
                while (more(&tags)) {
                    const uint32_t k = number(&tags), i = number(&tags);
                    if (tags.bad || k >= m->key_count || i >= m->value_count) return false;
                    const slice key = m->keys[k];
                    const value v = m->values[i];
                    if (is(key, "population")) people = v.amount;
                    if (!v.text.p) continue;
                    if (is(key, "name")) name = v.text;
                    else if (is(key, "name_en")) english = v.text;
                    else if (is(key, "kind")) what = v.text;
                    else if (is(key, "ref")) ref = v.text;
                    else if (which == L_POIS) for (int32_t n = 0; n < 8; ++n) if (is(key, poi_keys[n])) poi[n] = v.text;
                }
                if (tags.bad) return false;
            } else if (field == 24) type = number(&f);
            else if (field == 34) shape = child(&f);
            else skip(&f, field);
        }
        if (f.bad) return false;
        name = trimmed(name);
        english = trimmed(english);
        int32_t x, y;
        if (!name.n || !middle(shape, type == 2, &x, &y)) continue;
        if (english.n == name.n && !memcmp(english.p, name.p, name.n)) english.n = 0;
        const double across = (double)(1u << zoom), fx = (tx + (double)x / extent) / across, fy = (ty + (double)y / extent) / across, pi = 3.14159265358979323846;
        if (!(fabs(fx) < 2 && fabs(fy) < 2)) continue;                  /* on no map */
        entry e = {.ref = -1, .town = -1, .lon = fx * 360 - 180, .lat = atan(sinh(pi * (1 - 2 * fy))) * (180 / pi)};
        if (which == L_PLACES) {
            const int32_t tier = place_tier(what);
            if (tier < 0) continue;
            e.kind = PLACE;
            e.tier = (uint8_t)tier;
            e.people = people > 0 && people < 1e12 ? (int64_t)people : 0;
        } else if (which == L_POIS) {
            int32_t n = 0;
            while (n < 8 && !poi[n].p) ++n;
            if (n == 8 || !poi[n].n || is(poi[n], "yes")) continue;
            what = poi[n];
            e.kind = POI;
            e.tier = ONE_OF(what, "hospital", "clinic", "doctors", "pharmacy", "police", "fire_station", "shelter", "fuel", "ambulance_station", "charging_station") ? 2 : 4;
        } else if (which == L_TRANSIT) { e.kind = TRANSIT; e.tier = 3; }
        else if (which == L_STREETS) { e.kind = STREET; e.tier = street_tier(what); }
        else { e.kind = WATER; e.tier = 3; }
        const bool piece = e.kind == STREET || e.kind == WATER;
        /* Points near the edge are in the neighbouring tile as well. */
        if (!piece && (x < 0 || y < 0 || x >= (int32_t)extent || y >= (int32_t)extent)) continue;
        e.name = keep(m, name);
        e.alt = english.n ? keep(m, english) : -1;
        e.category = keep(m, what.p ? what : (slice){(const uint8_t *)"", 0});
        if (piece && ref.n) e.ref = keep(m, ref);
        if (m->failed) return false;
        if (piece) add(m, &m->pieces, e); else add_point(m, e);
    }
    return !m->failed;
}
static om_status read_tile(maker *m, const unsigned char *data, size_t size, int32_t zoom, uint32_t x, uint32_t y) {
    unsigned char *open = NULL;
    if (size > 1 && data[0] == 31 && data[1] == 139) {
        const om_status s = om_gunzip(data, size, 64u << 20, &open, &size);
        if (s != OM_OK) return s;
        data = open;
    }
    bool ok = true;
    for (reader r = {.p = data, .end = data + size}; ok && more(&r);) {
        const uint32_t tag = number(&r);
        if (tag != 26) { skip(&r, tag); ok = !r.bad; continue; }
        const reader in = child(&r);
        slice name = {0};
        for (reader scan = in; more(&scan) && !name.p;) { const uint32_t k = number(&scan); if (k == 10) name = words(&scan); else skip(&scan, k); }
        ok = !r.bad;
        for (layer i = 0; ok && i < LAYERS; ++i) if (is(name, layer_names[i])) ok = read_layer(m, in, i, zoom, x, y);
    }
    free(open);
    return ok ? OM_OK : m->failed ? OM_ERR_MEMORY : OM_ERR_FORMAT;
}

/* ---- The nearest town, within 40 km ---- */
enum { PER_DEGREE = 4 };
static double kilometers(double lat1, double lon1, double lat2, double lon2) {
    const double radians = 3.14159265358979323846 / 180, dx = (lon2 - lon1) * radians * cos((lat1 + lat2) / 2 * radians), dy = (lat2 - lat1) * radians;
    return 6371 * sqrt(dx * dx + dy * dy);
}
static int by_cell(const void *a, const void *b) {
    const town *p = a, *q = b;
    return p->x != q->x ? (p->x > q->x) - (p->x < q->x) : p->y != q->y ? (p->y > q->y) - (p->y < q->y) : (p->turn > q->turn) - (p->turn < q->turn);
}
static bool gather_towns(maker *m) {
    for (size_t i = 0; i < m->points.count; ++i) {
        const entry *e = &m->points.all[i];
        if (e->kind != PLACE || e->tier > 3) continue;
        if (!grow((void **)&m->towns, m->town_count, &m->town_room, sizeof *m->towns)) return false;
        m->towns[m->town_count] = (town){(int32_t)floor(e->lon * PER_DEGREE), (int32_t)floor(e->lat * PER_DEGREE), e->name, e->lon, e->lat, (int32_t)m->town_count};
        ++m->town_count;
    }
    if (m->town_count) qsort(m->towns, m->town_count, sizeof *m->towns, by_cell);
    return true;
}
static int32_t nearest(const maker *m, double lon, double lat) {
    const int32_t cx = (int32_t)floor(lon * PER_DEGREE), cy = (int32_t)floor(lat * PER_DEGREE);
    int32_t best = -1;
    double least = 40;
    for (int32_t x = cx - 1; x <= cx + 1; ++x) {
        size_t low = 0, high = m->town_count;
        while (low < high) { const size_t at = (low + high) / 2; if (m->towns[at].x < x || (m->towns[at].x == x && m->towns[at].y < cy - 1)) low = at + 1; else high = at; }
        for (; low < m->town_count && m->towns[low].x == x && m->towns[low].y <= cy + 1; ++low) {
            const double d = kilometers(lat, lon, m->towns[low].lat, m->towns[low].lon);
            if (best < 0 ? d <= least : d < least) { least = d; best = (int32_t)low; }
        }
    }
    return best;
}

/* ---- Pieces with the same name near the same town become one, placed at the piece nearest to the middle of all ---- */
static int by_group(const void *a, const void *b) {
    const entry *p = *(const entry *const *)a, *q = *(const entry *const *)b;
    if (p->kind != q->kind) return p->kind < q->kind ? -1 : 1;
    if (p->name != q->name) return p->name < q->name ? -1 : 1;
    if (p->town != q->town) return p->town < q->town ? -1 : 1;
    return p < q ? -1 : p > q;
}
static bool join(maker *m) {
    const size_t n = m->pieces.count;
    const entry **order = malloc((n + 1) * sizeof *order);
    if (!order) return false;
    for (size_t i = 0; i < n; ++i) { m->pieces.all[i].town = nearest(m, m->pieces.all[i].lon, m->pieces.all[i].lat); order[i] = &m->pieces.all[i]; }
    qsort(order, n, sizeof *order, by_group);
    for (size_t i = 0, end; i < n && !m->failed; i = end) {
        entry e = *order[i];
        double lon = 0, lat = 0, least = INFINITY;
        for (end = i; end < n && order[end]->kind == e.kind && order[end]->name == e.name && order[end]->town == e.town; ++end) { }
        for (size_t k = i; k < end; ++k) { lon += order[k]->lon / (double)(end - i); lat += order[k]->lat / (double)(end - i); }
        for (size_t k = i; k < end; ++k) {
            const entry *o = order[k];
            const double d = kilometers(lat, lon, o->lat, o->lon);
            if (d < least) { least = d; e.lon = o->lon; e.lat = o->lat; }
            if (o->tier < e.tier) { e.tier = o->tier; e.category = o->category; }
            if (e.alt < 0) e.alt = o->alt;
            if (e.ref < 0) e.ref = o->ref;
        }
        add(m, &m->points, e);
    }
    free((void *)order);
    return !m->failed;
}

/* ---- The file ---- */
static const char tables[] =
    "PRAGMA journal_mode = OFF; PRAGMA synchronous = OFF; PRAGMA cache_size = -131072;"
    "CREATE TABLE meta (key TEXT PRIMARY KEY, value TEXT NOT NULL);"
    "CREATE TABLE entries (id INTEGER PRIMARY KEY, name TEXT NOT NULL, kind TEXT NOT NULL, category TEXT NOT NULL, near TEXT, lon REAL NOT NULL, lat REAL NOT NULL,"
    " tier INTEGER NOT NULL, population INTEGER NOT NULL, reference TEXT, match_name TEXT NOT NULL, match_ref TEXT NOT NULL, detail TEXT, alt_name TEXT, match_alt TEXT NOT NULL);"
    "CREATE INDEX entries_location ON entries (kind, lat, lon);"
    "CREATE VIRTUAL TABLE entries_fts USING fts5(terms, content = '', prefix = '2 3', tokenize = 'unicode61 remove_diacritics 2');"
    "BEGIN;";
static bool step(sqlite3_stmt *q) { const bool ok = sqlite3_step(q) == SQLITE_DONE; sqlite3_reset(q); return ok; }
static void bind_text(sqlite3_stmt *q, int at, const char *text) { if (text) sqlite3_bind_text(q, at, text, -1, SQLITE_TRANSIENT); else sqlite3_bind_null(q, at); }
static om_status write_all(maker *m, sqlite3 *db, const char *sha256, uint64_t tiles, om_progress tell, void *with, om_stop stop, void *stop_with) {
    enum { ROOM = 1 << 16 };
    sqlite3_stmt *row = NULL, *terms = NULL, *meta = NULL;
    char *all = malloc(ROOM), *canon = malloc(ROOM), stats[400], number_of[16], now[24];
    om_status s = !all || !canon ? OM_ERR_MEMORY : OM_OK;
    uint64_t counts[KINDS] = {0};
    if (s == OM_OK && (sqlite3_exec(db, tables, NULL, NULL, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, "INSERT INTO entries (id, name, kind, category, near, lon, lat, tier, population, reference, match_name, match_ref, alt_name, match_alt) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?)", -1, &row, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, "INSERT INTO entries_fts (rowid, terms) VALUES (?, ?)", -1, &terms, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, "INSERT INTO meta (key, value) VALUES (?, ?)", -1, &meta, NULL) != SQLITE_OK)) s = OM_ERR_IO;
    for (size_t i = 0; i < m->points.count && s == OM_OK; ++i) {
        const entry *e = &m->points.all[i];
        if (i % 4096 == 0) { if (stop && stop(stop_with)) { s = OM_STOPPED; break; } if (tell) tell(with, OM_STEP_INDEX, 500 + 500 * i / m->points.count, 1000); }
        const int32_t at = e->kind == PLACE ? -1 : nearest(m, e->lon, e->lat);
        const char *name = m->text + e->name, *category = m->text + e->category, *alt = e->alt < 0 ? NULL : m->text + e->alt, *ref = e->ref < 0 ? NULL : m->text + e->ref;
        const char *near_to = at < 0 || m->towns[at].name == e->name ? NULL : m->text + m->towns[at].name;
        ++counts[e->kind];
        sqlite3_bind_int64(row, 1, (sqlite3_int64)i);
        bind_text(row, 2, name);
        bind_text(row, 3, kind_names[e->kind]);
        bind_text(row, 4, category);
        bind_text(row, 5, near_to);
        sqlite3_bind_double(row, 6, e->lon);
        sqlite3_bind_double(row, 7, e->lat);
        sqlite3_bind_int(row, 8, e->tier);
        sqlite3_bind_int64(row, 9, e->people);
        bind_text(row, 10, ref);
        om_canonical_stored(m->rules, name, canon, ROOM);
        bind_text(row, 11, canon);
        om_canonical_stored(m->rules, ref ? ref : "", canon, ROOM);
        bind_text(row, 12, canon);
        bind_text(row, 13, alt);
        om_canonical_stored(m->rules, alt ? alt : "", canon, ROOM);
        bind_text(row, 14, canon);
        const char *said[] = {name, alt, ref, near_to, om_category_said(category)};
        size_t n = 0;
        *all = 0;
        for (int32_t k = 0; k < 5; ++k) if (said[k]) n = om_expand(said[k], all, n, ROOM);
        sqlite3_bind_int64(terms, 1, (sqlite3_int64)i);
        bind_text(terms, 2, all);
        if (!step(row) || !step(terms)) s = OM_ERR_IO;
    }
    snprintf(stats, sizeof stats, "{\"tiles\":%llu,\"places\":%llu,\"streets\":%llu,\"pois\":%llu,\"transit\":%llu,\"water\":%llu,\"addresses\":0}", tiles, counts[PLACE], counts[STREET], counts[POI], counts[TRANSIT], counts[WATER]);
    snprintf(number_of, sizeof number_of, "%d", OM_INDEX_SCHEMA);
    om_now(now);
    const char *said[][2] = {{"schema", number_of}, {"package_sha256", sha256}, {"built_at", now}, {"stats", stats}};
    for (int32_t i = 0; i < 4 && s == OM_OK; ++i) { bind_text(meta, 1, said[i][0]); bind_text(meta, 2, said[i][1]); if (!step(meta)) s = OM_ERR_IO; }
    sqlite3_finalize(row);
    sqlite3_finalize(terms);
    sqlite3_finalize(meta);
    if (s == OM_OK && sqlite3_exec(db, "COMMIT; INSERT INTO entries_fts (entries_fts) VALUES ('optimize');", NULL, NULL, NULL) != SQLITE_OK) s = OM_ERR_IO;
    free(all);
    free(canon);
    return s;
}

om_status om_make_index(const char *package, const char *sha256, const char *out, om_progress tell, void *with, om_stop stop, void *stop_with) {
    maker m = {0};
    sqlite3 *db = om_database(package), *to = NULL;
    sqlite3_stmt *q = NULL;
    int32_t zoom = -1;
    uint64_t total = 0, done = 0;
    om_status s = OM_OK;
    UErrorCode e = U_ZERO_ERROR;
    m.rules = ucasemap_open("", 0, &e);
    if (U_FAILURE(e)) { sqlite3_close(db); return OM_ERR_MEMORY; }
    if (!db || sqlite3_prepare_v2(db, "SELECT CAST(value AS INTEGER) FROM metadata WHERE name = 'maxzoom'", -1, &q, NULL) != SQLITE_OK) s = OM_ERR_FORMAT;
    if (s == OM_OK && sqlite3_step(q) == SQLITE_ROW) zoom = sqlite3_column_int(q, 0);
    sqlite3_finalize(q);
    q = NULL;
    if (s == OM_OK && (zoom < 0 || zoom > 22 || sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM tiles WHERE zoom_level = ?", -1, &q, NULL) != SQLITE_OK)) s = OM_ERR_FORMAT;
    if (s == OM_OK) { sqlite3_bind_int(q, 1, zoom); if (sqlite3_step(q) == SQLITE_ROW) total = (uint64_t)sqlite3_column_int64(q, 0); else s = OM_ERR_FORMAT; }
    sqlite3_finalize(q);
    q = NULL;
    if (s == OM_OK && sqlite3_prepare_v2(db, "SELECT tile_column, tile_row, tile_data FROM tiles WHERE zoom_level = ?", -1, &q, NULL) != SQLITE_OK) s = OM_ERR_FORMAT;
    if (s == OM_OK) sqlite3_bind_int(q, 1, zoom);
    while (s == OM_OK) {
        if (done % 256 == 0) { if (stop && stop(stop_with)) { s = OM_STOPPED; break; } if (tell && total) tell(with, OM_STEP_INDEX, 500 * done / total, 1000); }
        const int got = sqlite3_step(q);
        if (got != SQLITE_ROW) { if (got != SQLITE_DONE) s = OM_ERR_FORMAT; break; }
        const int64_t x = sqlite3_column_int64(q, 0), y = ((int64_t)1 << zoom) - 1 - sqlite3_column_int64(q, 1);
        const unsigned char *data = sqlite3_column_blob(q, 2);
        const int size = sqlite3_column_bytes(q, 2);
        if (x < 0 || y < 0 || x >> zoom || y >> zoom) s = OM_ERR_FORMAT;
        else if (data) s = read_tile(&m, data, (size_t)size, zoom, (uint32_t)x, (uint32_t)y);
        ++done;
    }
    sqlite3_finalize(q);
    sqlite3_close(db);
    if (s == OM_OK && (!gather_towns(&m) || !join(&m))) s = OM_ERR_MEMORY;
    if (s == OM_OK) {
        om_remove_file(out);
        if (sqlite3_open_v2(out, &to, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_NOMUTEX, NULL) != SQLITE_OK) s = OM_ERR_IO;
        else s = write_all(&m, to, sha256, done, tell, with, stop, stop_with);
        if (sqlite3_close(to) != SQLITE_OK && s == OM_OK) s = OM_ERR_IO;
        if (s != OM_OK) om_remove_file(out);
    }
    free(m.text);
    free(m.kept);
    free(m.points.all);
    free(m.pieces.all);
    free(m.seen);
    free(m.towns);
    free(m.values);
    free(m.keys);
    ucasemap_close(m.rules);
    return s;
}
