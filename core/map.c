/* The installed regions: <folder>/<region>/active.json names the version in use, versions/<version>/package.mbtiles holds
   its tiles and record.json says where on earth they are. Tiles that were read are kept for a while. */
#include "internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <intrin.h>
#include <windows.h>

enum { SLOTS = 2048, OPEN_PACKAGES = 32, HEAVIEST = 256 << 20 };
#define PI 3.14159265358979323846

typedef struct source { om_id id; char *file; double left, top, right, bottom; SRWLOCK lock; om_package *package; uint64_t turn; } source;
typedef enum state { FREE, LOADING, READY, BROKEN } state;
typedef struct slot { state state; int32_t source, z, x, y; uint64_t turn; om_tile *tile; size_t weight; } slot;        /* tile NULL: there is none */
struct om_map {
    source *sources;                     /* the maps, the overview, and then what is laid on the maps */
    om_id *ids;
    int32_t count;                       /* of the maps */
    int32_t first[OM_PARTS + 1];            /* where the sources of each part begin; the maps begin at 0. Beyond the last: contour lines in metres, and in feet */
    SRWLOCK lock;                        /* of all below */
    CONDITION_VARIABLE loaded;
    uint64_t turn;
    size_t weight;
    slot slots[SLOTS];
    long volatile open;
};

const char *om_version(void) { return OM_VERSION; }
om_point om_from_degrees(double lon, double lat) {
    lat = fmax(-85.0511287798, fmin(85.0511287798, lat));
    return (om_point){lon / 360 + .5, (1 - log(tan(PI / 4 + lat * PI / 360)) / PI) / 2};
}
om_point om_to_degrees(om_point p) { return (om_point){(p.x - .5) * 360, 180 / PI * atan(sinh(PI * (1 - 2 * p.y)))}; }

/* Where the value of a key begins, or NULL */
static const char *value_of(const char *text, const char *key) {
    char quoted[40];
    snprintf(quoted, sizeof quoted, "\"%s\"", key);
    const char *p = strstr(text, quoted);
    if (!p) return NULL;
    p += strlen(quoted);
    p += strspn(p, " \t\r\n");
    if (*p++ != ':') return NULL;
    return p + strspn(p, " \t\r\n");
}
/* Nothing that leads to another folder */
static bool plain(const char *s, size_t n) {
    if (n < 1 || n > 63) return false;
    for (size_t i = 0; i < n; ++i) {
        const char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '_' || (c == '.' && i && s[i - 1] != '.'))) return false;
    }
    return true;
}
/* What a region has: the map itself, and in folders of their own what is laid on it */
static const struct { const char *folder, *file; } parts[OM_PARTS] = {{"", "package.mbtiles"}, {"terrain/", "terrain.mbtiles"}, {"overlays/", "overlays.mbtiles"}, {"extras/", "extras.sqlite"}};
static bool read_source(source *r, const char *folder, om_source what) {
    const size_t room = strlen(folder) + 256;
    char *path = malloc(room), *active = NULL, *record = NULL;
    size_t size;
    bool ok = false;
    if (path && plain(r->id.text, strlen(r->id.text))) {
        snprintf(path, room, "%s/%s/%sactive.json", folder, r->id.text, parts[what].folder);
        active = (char *)om_read_file(path, 1 << 16, &size);
        const char *v = active ? value_of(active, "version") : NULL;
        const size_t n = v && *v == '"' ? strcspn(++v, "\"") : 0;
        if (plain(v, n)) {
            snprintf(path, room, "%s/%s/%sversions/%.*s/record.json", folder, r->id.text, parts[what].folder, (int)n, v);
            record = (char *)om_read_file(path, 1 << 20, &size);
            snprintf(path, room, "%s/%s/%sversions/%.*s/%s", folder, r->id.text, parts[what].folder, (int)n, v, parts[what].file);
            /* The records of places do not say where they are: that is known from the map. */
            const char *bounds = record && what != OM_PART_PLACES ? value_of(record, "bounds") : NULL, *keys[] = {"west", "south", "east", "north"};
            double at[4];
            ok = bounds != NULL;
            for (int32_t i = 0; i < 4 && ok; ++i) {
                const char *number = value_of(bounds, keys[i]);
                char *end = NULL;
                at[i] = number ? strtod(number, &end) : 0;
                ok = number && end != number && fabs(at[i]) <= 360;
            }
            if (ok) {
                const om_point low = om_from_degrees(at[0], at[3]), high = om_from_degrees(at[2], at[1]);
                r->left = low.x; r->top = low.y; r->right = high.x; r->bottom = high.y;
            }
            ok |= what == OM_PART_PLACES && record;
            if (ok) r->file = path;
        }
    }
    free(active);
    free(record);
    if (!ok) free(path);
    return ok;
}

om_status om_open(const char *overview, const char *folder, om_map **map) {
    if (!map) return OM_ERR_ARGUMENT;
    *map = NULL;
    if (!overview || !*overview) return OM_ERR_ARGUMENT;
    int32_t n = 0;
    om_id *names = om_list_folders(folder && *folder ? folder : "\x01", &n);
    om_map *m = calloc(1, sizeof *m);
    if (m) {
        InitializeSRWLock(&m->lock);
        InitializeConditionVariable(&m->loaded);
        m->sources = calloc((size_t)n * OM_PARTS + 1, sizeof *m->sources);
        m->ids = names;
    }
    if (!names || !m || !m->sources) { if (!m) free(names); om_close(m); return OM_ERR_MEMORY; }
    for (int32_t i = 0; i < n; ++i) {
        source r = {.id = names[i]};
        if (!read_source(&r, folder, OM_PART_MAP)) continue;
        m->ids[m->count] = r.id;
        m->sources[m->count++] = r;
    }
    source *world = &m->sources[m->count];
    *world = (source){.right = 1, .bottom = 1};
    int32_t last = m->count + 1;
    for (om_source p = OM_PART_TERRAIN; p < OM_PARTS; ++p) {
        m->first[p] = last;
        for (int32_t i = 0; i < m->count; ++i) {
            source r = m->sources[i];
            r.file = NULL;
            if (read_source(&r, folder, p)) m->sources[last++] = r;
        }
    }
    m->first[OM_PARTS] = last;
    world->file = malloc(strlen(overview) + 1);
    if (!world->file) { om_close(m); return OM_ERR_MEMORY; }
    strcpy(world->file, overview);
    world->package = om_package_open(overview, false);
    if (!world->package) { om_close(m); return OM_ERR_IO; }
    *map = m;
    return OM_OK;
}
void om_close(om_map *m) {
    if (!m) return;
    for (int32_t i = 0; i < SLOTS; ++i) om_tile_drop(m->slots[i].tile);
    for (int32_t i = 0; m->sources && (i <= m->count || i < m->first[OM_PARTS]); ++i) { om_package_close(m->sources[i].package); free(m->sources[i].file); }
    free(m->sources);
    free(m->ids);
    free(m);
}
int32_t om_region_count(const om_map *m) { return m ? m->count : 0; }
const char *om_region_id(const om_map *m, int32_t i) { return m && i >= 0 && i < m->count ? m->ids[i].text : NULL; }

void om_region_files(const om_map *m, int32_t i, const char **file, const char **extras, om_point *low, om_point *high) {
    const source *r = &m->sources[i];
    *file = r->file;
    *extras = NULL;
    *low = (om_point){r->left, r->top};
    *high = (om_point){r->right, r->bottom};
    for (int32_t k = m->first[OM_PART_PLACES]; k < m->first[OM_PARTS]; ++k) if (!strcmp(m->sources[k].id.text, r->id.text)) *extras = m->sources[k].file;
}

/* Closes the package that was not used for the longest time, if nobody is reading it. */
static void close_one(om_map *m) {
    source *oldest = NULL;
    for (int32_t i = 0; i < m->first[OM_PARTS]; ++i) {
        source *r = &m->sources[i];
        if (i == m->count || !TryAcquireSRWLockExclusive(&r->lock)) continue;
        const bool better = r->package && (!oldest || r->turn < oldest->turn);
        if (better && oldest) ReleaseSRWLockExclusive(&oldest->lock);
        if (better) oldest = r; else ReleaseSRWLockExclusive(&r->lock);
    }
    if (!oldest) return;
    om_package_close(oldest->package);
    oldest->package = NULL;
    InterlockedDecrement(&m->open);
    ReleaseSRWLockExclusive(&oldest->lock);
}

/* Heights are in a picture: 256 times red, and green, and a 256th of blue, from 32768 metres below the sea on. */
static om_status read_ground(const unsigned char *data, size_t size, om_tile **tile) {
    uint32_t *p;
    const om_status s = om_webp_read(data, size, OM_GROUND, OM_GROUND, &p);
    if (s != OM_OK) return s;
    om_tile *t = calloc(1, sizeof *t);
    if (t) t->heights = malloc(OM_GROUND * OM_GROUND * sizeof *t->heights);
    if (t && t->heights) {
        for (int32_t i = 0; i < OM_GROUND * OM_GROUND; ++i) t->heights[i] = (float)(p[i] & 0xffffff) / 256 - 32768;
        t->owners = 1;
        *tile = t;
    } else free(t);
    free(p);
    return *tile ? OM_OK : OM_ERR_MEMORY;
}

typedef struct gathering { om_builder b; double across; int32_t x, y; } gathering;
static bool gather(void *with, const char *category, const char *name, double lon, double lat) {
    /* What a place without a name is called is what its symbol says already. */
    static const struct { const char *category, *plain; uint8_t kind; } all[] = {{"fuel", "Fuel station", OM_K_FUEL}, {"charging_station", "Charging station", OM_K_CHARGING_STATION}, {"shelter", "Shelter", OM_K_SHELTER},
        {"drinking_water", "Drinking water", OM_K_DRINKING_WATER}, {"camp_site", "Campground", OM_K_CAMP_SITE}, {"toilets", "Toilets", OM_K_TOILETS}};
    gathering *g = with;
    for (int32_t i = 0; i < 6; ++i) {
        if (strcmp(category, all[i].category)) continue;
        const om_point p = om_from_degrees(lon, lat);
        const double x = (p.x * g->across - g->x) * 4096, y = (p.y * g->across - g->y) * 4096;
        if (!(x >= 0 && y >= 0 && x < 4096 && y < 4096)) return true;
        const om_unit u = {(int16_t)x, (int16_t)y};
        return om_build(&g->b, OM_L_STATIONS, (om_feature){.type = 1, .kind = all[i].kind}, &u, 1, *name && _stricmp(name, all[i].plain) ? name : NULL);
    }
    return true;
}
static om_status read_places(om_package *p, int32_t z, int32_t x, int32_t y, om_tile **tile) {
    gathering g = {.b = {.t = calloc(1, sizeof *g.b.t)}, .across = (double)(1 << z), .x = x, .y = y};
    if (!g.b.t) return OM_ERR_MEMORY;
    g.b.t->owners = 1;
    const om_point low = om_to_degrees((om_point){x / g.across, (y + 1) / g.across}), high = om_to_degrees((om_point){(x + 1) / g.across, y / g.across});
    const om_status s = om_package_places(p, low.x, low.y, high.x, high.y, gather, &g);
    if (s != OM_OK || !g.b.t->feature_count) om_tile_drop(g.b.t); else *tile = g.b.t;
    return s;
}

static om_status load(om_map *m, int32_t index, int32_t z, int32_t x, int32_t y, uint64_t turn, om_tile **tile) {
    *tile = NULL;
    if (index >= m->first[OM_PARTS]) return om_contours(m, z, x, y, index > m->first[OM_PARTS], tile);
    source *r = &m->sources[index];
    if (m->open >= OPEN_PACKAGES) close_one(m);
    AcquireSRWLockExclusive(&r->lock);
    r->turn = turn;
    if (!r->package && (r->package = om_package_open(r->file, index >= m->first[OM_PART_PLACES])) != NULL) InterlockedIncrement(&m->open);
    if (index >= m->first[OM_PART_PLACES]) {
        const om_status s = r->package ? read_places(r->package, z, x, y, tile) : OM_ERR_IO;
        ReleaseSRWLockExclusive(&r->lock);
        return s;
    }
    const unsigned char *data = NULL;
    unsigned char *copy = NULL;
    size_t size = 0;
    om_status s = r->package ? om_package_tile(r->package, z, x, y, &data, &size) : OM_ERR_IO;
    if (s == OM_OK && size) {
        copy = malloc(size);
        if (copy) memcpy(copy, data, size); else s = OM_ERR_MEMORY;
    }
    ReleaseSRWLockExclusive(&r->lock);
    const bool ground = index >= m->first[OM_PART_TERRAIN] && index < m->first[OM_PART_LAID];
    if (copy && ground) s = read_ground(copy, size, tile);
    else if (copy) s = om_tile_read(copy, size, index == m->count, m->ids, m->count, tile);
    free(copy);
    return s;
}

/* The tile, or NULL if there is none there. Whoever asks for one that is being read waits for it. */
static om_status get(om_map *m, int32_t index, int32_t z, int32_t x, int32_t y, om_tile **tile) {
    *tile = NULL;
    AcquireSRWLockExclusive(&m->lock);
    slot *s;
    for (;;) {
        s = NULL;
        slot *oldest = NULL;
        for (int32_t i = 0; i < SLOTS && !s; ++i) {
            slot *q = &m->slots[i];
            if (q->state != FREE && q->x == x && q->y == y && q->z == z && q->source == index) s = q;
            else if (q->state != LOADING && (!oldest || q->state == FREE || (oldest->state != FREE && q->turn < oldest->turn))) oldest = q;
        }
        if (s && s->state != LOADING) {
            s->turn = ++m->turn;
            const om_status result = s->state == BROKEN ? OM_ERR_FORMAT : OM_OK;
            if ((*tile = s->tile) != NULL) InterlockedIncrement(&s->tile->owners);
            ReleaseSRWLockExclusive(&m->lock);
            return result;
        }
        if (!s && oldest) { s = oldest; break; }
        SleepConditionVariableSRW(&m->loaded, &m->lock, INFINITE, 0);
    }
    m->weight -= s->weight;
    om_tile_drop(s->tile);
    const uint64_t turn = ++m->turn;
    *s = (slot){.state = LOADING, .source = index, .z = z, .x = x, .y = y, .turn = turn};
    ReleaseSRWLockExclusive(&m->lock);
    om_tile *t;
    const om_status result = load(m, index, z, x, y, turn, &t);
    AcquireSRWLockExclusive(&m->lock);
    if (result == OM_OK || result == OM_ERR_FORMAT) {
        s->state = result == OM_OK ? READY : BROKEN;
        s->tile = t;
        s->weight = t ? om_tile_weight(t) : 0;
        m->weight += s->weight;
        if (t) InterlockedIncrement(&t->owners);
        while (m->weight > HEAVIEST) {
            slot *oldest = NULL;
            for (int32_t i = 0; i < SLOTS; ++i) {
                slot *q = &m->slots[i];
                if (q->state == READY && q->weight && q != s && (!oldest || q->turn < oldest->turn)) oldest = q;
            }
            if (!oldest) break;
            m->weight -= oldest->weight;
            om_tile_drop(oldest->tile);
            *oldest = (slot){0};
        }
    } else *s = (slot){0};                                             /* may work next time */
    WakeAllConditionVariable(&m->loaded);
    ReleaseSRWLockExclusive(&m->lock);
    *tile = t;
    return result;
}

static void add(om_map *m, om_founds *out, int32_t index, int32_t z, int32_t x, int32_t y) {
    om_tile *t;
    const om_status s = get(m, index, z, x, y, &t);
    if (s != OM_OK) out->status = s;
    if (t) out->at[out->count++] = (om_found){.tile = t, .overview = index == m->count, .z = z, .x = x, .y = y};
}
static bool touches(const source *r, double across, int32_t x, int32_t y) { return !(r->right * across < x || r->left * across > x + 1 || r->bottom * across < y || r->top * across > y + 1); }
bool om_has_ground(const om_map *m, int32_t z, int32_t x, int32_t y) {
    for (int32_t i = m->first[OM_PART_TERRAIN]; i < m->first[OM_PART_LAID]; ++i) if (touches(&m->sources[i], (double)(1 << z), x, y)) return true;
    return false;
}
om_tile *om_ground(om_map *m, int32_t z, int32_t x, int32_t y, om_status *s) {
    /* Where regions meet, both have the same. */
    for (int32_t i = m->first[OM_PART_TERRAIN]; i < m->first[OM_PART_LAID]; ++i) {
        if (!touches(&m->sources[i], (double)(1 << z), x, y)) continue;
        om_tile *t;
        const om_status got = get(m, i, z, x, y, &t);
        if (got != OM_OK) *s = got;
        if (t) return t;
    }
    return NULL;
}
int32_t om_laid(const om_map *m, om_view v, om_source what, const char **ids, int32_t most) {
    const double scale = 512 * pow(2, v.zoom), w = v.width / 2 / scale, top = v.center.y - v.height / 2 / scale, bottom = v.center.y + v.height / 2 / scale;
    int32_t n = 0;
    const int32_t end = what == OM_PART_MAP ? m->count : m->first[what + 1];          /* without the overview */
    for (int32_t i = m->first[what]; i < end; ++i) {
        const source *r = &m->sources[i];
        bool seen = false;
        for (int32_t turn = -1; turn <= 1; ++turn) seen |= r->left + turn <= v.center.x + w && r->right + turn >= v.center.x - w;
        if (!seen || r->top > bottom || r->bottom < top) continue;
        if (n < most) ids[n] = r->id.text;
        ++n;
    }
    return n;
}
uint32_t om_available(const om_map *m, om_view v) {
    const char *id;
    if (!m) return 0;
    return (om_laid(m, v, OM_PART_TERRAIN, &id, 0) ? OM_SHOW_SHADING | OM_SHOW_CONTOURS : 0) | (om_laid(m, v, OM_PART_LAID, &id, 0) ? OM_SHOW_FLOOD | OM_SHOW_LANDS : 0) |
        (om_laid(m, v, OM_PART_PLACES, &id, 0) ? OM_SHOW_OUTDOOR | OM_SHOW_FUEL : 0) | (om_laid(m, v, OM_PART_MAP, &id, 0) ? OM_SHOW_SHOPS | OM_SHOW_SIGHTS | OM_SHOW_SERVICES : 0);
}
float om_shown_from(uint32_t layer) {
    return layer == OM_SHOW_CONTOURS ? (float)OM_CONTOURS_FROM : layer == OM_SHOW_FLOOD ? 9.0f : layer == OM_SHOW_LANDS ? (float)OM_OVERVIEW_ONLY : layer == OM_SHOW_OUTDOOR || layer == OM_SHOW_FUEL ? (float)OM_PLACES_FROM :
        layer & (OM_SHOW_SHOPS | OM_SHOW_SIGHTS | OM_SHOW_SERVICES) ? (float)OM_POIS_FROM : 0;
}
void om_find(om_map *m, int32_t z, int32_t x, int32_t y, bool fine, uint32_t show, om_stop stop, void *with, om_founds *out) {
    out->count = 0;
    out->status = OM_OK;
    const int32_t up = z > OM_DEEPEST ? z - OM_DEEPEST : 0, rz = z - up, rx = x >> up, ry = y >> up;
    const double across = (double)(1 << rz);
    for (int32_t i = 0; i < m->count && z >= OM_OVERVIEW_ONLY && out->count < OM_MOST_REGIONS; ++i) {
        if (!touches(&m->sources[i], across, rx, ry)) continue;
        if (stop && stop(with)) { out->status = OM_STOPPED; return; }
        add(m, out, i, rz, rx, ry);
    }
    if (show & (OM_SHOW_FLOOD | OM_SHOW_LANDS)) for (int32_t i = m->first[OM_PART_LAID], n = 0; i < m->first[OM_PART_PLACES] && z >= OM_OVERVIEW_ONLY && n < OM_MOST_REGIONS; ++i) {
        if (!touches(&m->sources[i], across, rx, ry)) continue;
        if (stop && stop(with)) { out->status = OM_STOPPED; return; }
        add(m, out, i, rz, rx, ry);
        ++n;
    }
    if (show & (OM_SHOW_OUTDOOR | OM_SHOW_FUEL) && z >= OM_PLACES_FROM) {
        /* Of a larger square until streets fill the view */
        const int32_t back = rz < OM_DEEPEST ? rz - OM_PLACES_FROM : 0;
        for (int32_t i = m->first[OM_PART_PLACES], n = 0; i < m->first[OM_PARTS] && n < OM_MOST_REGIONS; ++i) {
            if (!touches(&m->sources[i], across, rx, ry)) continue;
            if (stop && stop(with)) { out->status = OM_STOPPED; return; }
            add(m, out, i, rz - back, rx >> back, ry >> back);
            ++n;
        }
    }
    if (show & OM_SHOW_CONTOURS && z >= OM_CONTOURS_FROM && om_has_ground(m, rz, rx, ry)) {
        if (stop && stop(with)) { out->status = OM_STOPPED; return; }
        add(m, out, m->first[OM_PARTS] + (show & OM_FEET ? 1 : 0), rz, rx, ry);
    }
    const int32_t high = z > OM_OVERVIEW_DEEPEST ? z - OM_OVERVIEW_DEEPEST : 0;
    add(m, out, m->count, z - high, x >> high, y >> high);
    if (!fine || z > OM_FINE_BORDERS) return;
    for (int32_t i = 0; i < 16; ++i) {
        const int32_t before = out->count;
        add(m, out, m->count, z + 2, x * 4 + i % 4, y * 4 + i / 4);
        if (out->count > before) out->at[before].fine = true;
    }
}
void om_founds_drop(om_founds *f) {
    for (int32_t i = 0; i < f->count; ++i) om_tile_drop(f->at[i].tile);
    f->count = 0;
}
