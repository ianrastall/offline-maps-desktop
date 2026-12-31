/* Finding by name: cities, towns and villages in lists of our own, which are quick; everything else in the indexes that lie
   beside the maps, those of the nearest regions first. The files of the maps are only read. */
#include "internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <winsqlite/winsqlite3.h>

enum { KEPT_OPEN = 24, MOST_ROWS = 8000, MOST_HITS = 200, PHRASES = 12, BOOSTED = 6 };
#define MAGIC "OMTOWNS1"
typedef struct region {
    om_id id;
    char label[96], label_words[128];
    char *index, *extras;                /* files; extras may be NULL */
    double west, south, east, north;
    const unsigned char *volatile towns; /* the list, once there is one: a mapped file */
    size_t towns_size;
    bool failed;
    sqlite3 *db[2];
    bool scanned;                        /* its list, in this search: another may be learned meanwhile */
    int32_t group;                       /* for this search: 0 here, 1 where a town in the query is, 2 elsewhere */
    double away, area;
} region;
struct om_finder {
    region *regions;
    int32_t count;
    char *cache;
    SRWLOCK lock;                        /* of the databases */
    long volatile searching, ready;
    int32_t open;
};

static double kilometers(double lat1, double lon1, double lat2, double lon2) {
    const double radians = 3.14159265358979323846 / 180;
    double across = fabs(lon2 - lon1);
    if (across > 180) across = 360 - across;
    const double dx = across * radians * cos((lat1 + lat2) / 2 * radians), dy = (lat2 - lat1) * radians;
    return 6371 * sqrt(dx * dx + dy * dy);
}

/* ---- The lists of settlements: a head, and one entry after another. Strings: name, English name, and three to compare with ---- */
typedef struct head { char magic[8]; uint32_t count, size; } head;
typedef struct town { uint32_t population; int32_t lat, lon; uint8_t tier, category; uint16_t length; } town;      /* length: of the strings */
static const char *const town_categories[] = {"capital", "state_capital", "city", "town", "village"};

static bool sound(const unsigned char *p, size_t size) {
    head h;
    if (!p || size < sizeof h) return false;
    memcpy(&h, p, sizeof h);
    return !memcmp(h.magic, MAGIC, 8) && h.size == size && (size == sizeof h || !p[size - 1]);
}
static void town_file(const om_finder *f, const region *r, char *out, size_t size) {
    /* .../versions/<version>/search.sqlite */
    const char *end = strrchr(r->index, '/'), *begin = end;
    while (begin && begin > r->index && begin[-1] != '/') --begin;
    snprintf(out, size, "%s/%s+%.*s.towns", f->cache, r->id.text, begin ? (int)(end - begin) : 0, begin ? begin : "");
}
static bool take_towns(om_finder *f, region *r) {
    char file[1024];
    size_t size;
    town_file(f, r, file, sizeof file);
    const unsigned char *p = om_map_file(file, &size);
    if (!sound(p, size)) { om_unmap_file(p); return false; }
    r->towns_size = size;
    InterlockedExchangePointer((void *volatile *)&r->towns, (void *)p);
    InterlockedIncrement(&f->ready);
    return true;
}
static om_status make_towns(om_finder *f, region *r, om_stop stop, void *with) {
    sqlite3 *db = om_database(r->index);
    sqlite3_stmt *q = NULL;
    size_t room = 1 << 18, n = sizeof(head);
    unsigned char *all = malloc(room);
    head h = {0};
    memcpy(h.magic, MAGIC, sizeof h.magic);
    om_status s = !all ? OM_ERR_MEMORY : db && sqlite3_prepare_v2(db, "SELECT name, kind, category, tier, population, lat, lon, alt_name FROM entries ORDER BY id", -1, &q, NULL) == SQLITE_OK ? OM_OK : OM_ERR_IO;
    for (int32_t row = 0; s == OM_OK; ++row) {
        if (row % 512 == 0) {
            if (stop && stop(with)) { s = OM_STOPPED; break; }
            while (f->searching) { Sleep(20); if (stop && stop(with)) break; }                      /* it wants the disk */
        }
        const int got = sqlite3_step(q);
        if (got != SQLITE_ROW) { if (got != SQLITE_DONE) s = OM_ERR_IO; break; }
        const char *name = (const char *)sqlite3_column_text(q, 0), *kind = (const char *)sqlite3_column_text(q, 1), *category = (const char *)sqlite3_column_text(q, 2);
        if (!name || !kind || !category) continue;
        if (!strcmp(kind, "street") || !strcmp(kind, "water")) break;                                 /* all places come before them */
        if (strcmp(kind, "place")) continue;
        town t = {.category = 255};
        for (uint8_t i = 0; i < 5; ++i) if (!strcmp(category, town_categories[i])) t.category = i;
        const char *alt = (const char *)sqlite3_column_text(q, 7);
        if (t.category == 255 || strlen(name) > 400 || (alt && strlen(alt) > 400)) continue;
        char text[4096];
        const char *strings[5];
        char canon[600], typed[600], alt_canon[600];
        om_canonical(name, false, canon, sizeof canon);
        om_canonical(name, true, typed, sizeof typed);
        if (!strcmp(canon, typed)) *typed = 0;
        om_canonical(alt ? alt : "", false, alt_canon, sizeof alt_canon);
        strings[0] = name; strings[1] = alt ? alt : ""; strings[2] = canon; strings[3] = typed; strings[4] = alt_canon;
        size_t length = 0;
        for (int32_t i = 0; i < 5; ++i) { const size_t k = strlen(strings[i]) + 1; memcpy(text + length, strings[i], k); length += k; }
        const sqlite3_int64 people = sqlite3_column_int64(q, 4);
        t.tier = (uint8_t)sqlite3_column_int(q, 3);
        t.population = people < 0 ? 0 : people > UINT32_MAX ? UINT32_MAX : (uint32_t)people;
        const double lat = sqlite3_column_double(q, 5), lon = sqlite3_column_double(q, 6);
        if (!(fabs(lat) <= 90 && fabs(lon) <= 540)) continue;          /* on no map */
        t.lat = (int32_t)lround(lat * 1e6);
        t.lon = (int32_t)lround(lon * 1e6);
        t.length = (uint16_t)length;
        if (n + sizeof t + length > room) {
            unsigned char *more = realloc(all, room *= 2);
            if (!more) { s = OM_ERR_MEMORY; break; }
            all = more;
        }
        memcpy(all + n, &t, sizeof t);
        memcpy(all + n + sizeof t, text, length);
        n += sizeof t + length;
        ++h.count;
    }
    sqlite3_finalize(q);
    sqlite3_close(db);
    if (s == OM_OK) {
        char file[1024], prefix[80];
        h.size = (uint32_t)n;
        memcpy(all, &h, sizeof h);
        town_file(f, r, file, sizeof file);
        snprintf(prefix, sizeof prefix, "%s+", r->id.text);
        om_remove_files(f->cache, prefix);
        if (!om_write_file(file, all, n)) s = OM_ERR_IO;
    }
    free(all);
    return s;
}

om_status om_finder_open(const om_map *map, const char *cache, om_finder **finder) {
    if (!finder) return OM_ERR_ARGUMENT;
    *finder = NULL;
    if (!map || !cache) return OM_ERR_ARGUMENT;
    om_finder *f = calloc(1, sizeof *f);
    const int32_t n = om_region_count(map);
    if (f) { InitializeSRWLock(&f->lock); f->cache = _strdup(cache); f->regions = calloc((size_t)n + 1, sizeof *f->regions); }
    if (!f || !f->cache || !f->regions) { om_finder_close(f); return OM_ERR_MEMORY; }
    for (int32_t i = 0; i < n; ++i) {
        region *r = &f->regions[f->count];
        const char *file, *extras;
        om_point low, high;
        om_region_files(map, i, &file, &extras, &low, &high);
        const char *end = strrchr(file, '/');
        const size_t folder = end ? (size_t)(end - file) + 1 : 0;
        r->index = malloc(folder + 20);
        r->extras = extras ? _strdup(extras) : NULL;
        ++f->count;
        if (!r->index || (extras && !r->extras)) { om_finder_close(f); return OM_ERR_MEMORY; }
        memcpy(r->index, file, folder);
        strcpy(r->index + folder, "search.sqlite");
        snprintf(r->id.text, sizeof r->id.text, "%s", om_region_id(map, i));
        const om_point a = om_to_degrees(low), b = om_to_degrees(high);
        r->west = a.x; r->north = a.y; r->east = b.x; r->south = b.y;
        r->area = (r->east - r->west) * (r->north - r->south);
        om_region_label(r->id.text, r->label, sizeof r->label);
        om_canonical(r->label, false, r->label_words, sizeof r->label_words - 20);
        if (strstr(r->label, "USA")) strcat(r->label_words, " united states us");
    }
    *finder = f;
    return OM_OK;
}
void om_finder_close(om_finder *f) {
    if (!f) return;
    for (int32_t i = 0; f->regions && i < f->count; ++i) {
        region *r = &f->regions[i];
        om_unmap_file(r->towns);
        for (int32_t k = 0; k < 2; ++k) sqlite3_close(r->db[k]);
        free(r->index);
        free(r->extras);
    }
    free(f->regions);
    free(f->cache);
    free(f);
}
static double distance_to(const region *r, om_point p) {
    const double lat = fmax(r->south, fmin(r->north, p.y));
    double least = INFINITY;
    for (int32_t turn = -360; turn <= 360; turn += 360) { const double lon = fmax(r->west, fmin(r->east, p.x + turn)); least = fmin(least, kilometers(p.y, p.x + turn, lat, lon)); }
    return least;
}
void om_finder_progress(const om_finder *f, int32_t *ready, int32_t *all) { *ready = f ? (int32_t)f->ready : 0; *all = f ? f->count : 0; }
om_status om_finder_learn(om_finder *f, om_point from, om_stop stop, void *with) {
    if (!f) return OM_ERR_ARGUMENT;
    om_status result = OM_OK;
    for (int32_t i = 0; i < f->count; ++i) { if (stop && stop(with)) return OM_STOPPED; if (!f->regions[i].towns) take_towns(f, &f->regions[i]); }
    for (;;) {
        region *next = NULL;
        double least = INFINITY;
        for (int32_t i = 0; i < f->count; ++i) {
            region *r = &f->regions[i];
            if (r->towns || r->failed) continue;
            const double d = distance_to(r, from);
            if (!next || d < least) { next = r; least = d; }
        }
        if (!next) return result;
        const bool slow = SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);          /* the map goes before it at the disk */
        const om_status s = make_towns(f, next, stop, with);
        if (slow) SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_END);
        if (s == OM_STOPPED || s == OM_ERR_MEMORY) return s;
        if (s != OM_OK || !take_towns(f, next)) { next->failed = true; result = OM_ERR_IO; }           /* the rest is not held up by it */
    }
}

/* ---- What was asked, and how well a name fits ---- */
typedef struct asked {
    char canon[512];
    size_t length;
    char words[16][OM_WORD];
    size_t lengths[16];
    bool dense[16];
    int32_t count;
    char match[4096];
    om_point from;
    bool wide;
    struct { char category[64], words[700]; } categories[16];
    int32_t category_count, category_next;
} asked;

static bool has_word(const char *text, const char *w, size_t n, bool begins, bool dense) {
    for (const char *p = text; (p = strstr(p, w)) != NULL; ++p)
        if (dense || ((p == text || p[-1] == ' ') && (begins || !p[n] || p[n] == ' '))) return true;
    return false;
}
/* Whether every word from `first` on is in one of the texts. After the first three, which are names, a beginning needs three letters:
   "la v" is not a village. */
static bool all_words(const asked *a, int32_t first, const char *const *texts, int32_t count) {
    for (int32_t i = first; i < a->count; ++i) {
        bool ok = false;
        for (int32_t t = 0; t < count && !ok; ++t) ok = *texts[t] && has_word(texts[t], a->words[i], a->lengths[i], i == a->count - 1 && (t < 3 || a->lengths[i] >= 3), a->dense[i]);
        if (!ok) return false;
    }
    return true;
}
/* 0: not; 1: begins like the query; 2: is the query. "West Main Street" is one for "main street". */
static int32_t fits(const asked *a, const char *text) {
    static const char *const compass[] = {"n", "s", "e", "w", "ne", "nw", "se", "sw"};
    if (!*text) return 0;
    size_t n = strlen(text);
    int32_t best = 0;
    for (int32_t turn = 0; turn < 2; ++turn) {
        if (n >= a->length && !memcmp(text, a->canon, a->length)) best = n == a->length ? 2 : best ? best : 1;
        if (turn || best == 2) break;
        const char *space = memchr(text, ' ', n);
        if (space) for (int32_t i = 0; i < 8; ++i) if (strlen(compass[i]) == (size_t)(space - text) && !memcmp(compass[i], text, (size_t)(space - text))) { n -= (size_t)(space - text) + 1; text = space + 1; break; }
        const char *last = text + n;
        while (last > text && last[-1] != ' ') --last;
        if (last > text) for (int32_t i = 0; i < 8; ++i) if (strlen(compass[i]) == (size_t)(text + n - last) && !memcmp(compass[i], last, (size_t)(text + n - last))) { n = (size_t)(last - text) - 1; break; }
    }
    return best;
}
static const char *category_words(asked *a, const char *category) {
    for (int32_t i = 0; i < a->category_count; ++i) if (!strcmp(a->categories[i].category, category)) return a->categories[i].words;
    const int32_t at = a->category_next++ % 16;
    if (a->category_count < 16) ++a->category_count;
    snprintf(a->categories[at].category, sizeof a->categories[at].category, "%s", category);
    om_category_words(category, a->categories[at].words, sizeof a->categories[at].words);
    return a->categories[at].words;
}

typedef struct order { uint8_t weak, thing, second, third; double last; } order;       /* the smallest first */
static bool before(order a, order b) {
    if (a.weak != b.weak) return a.weak < b.weak;
    if (a.thing != b.thing) return a.thing < b.thing;
    if (a.second != b.second) return a.second < b.second;
    if (a.third != b.third) return a.third < b.third;
    return a.last < b.last;
}
/* "w main st" as "main st", unless the query begins with "w" as well */
static const char *without_compass(const char *name, const char *query, char *room, size_t size) {
    static const char *const compass[] = {"n ", "s ", "e ", "w ", "ne ", "nw ", "se ", "sw "};
    snprintf(room, size, "%s", name);
    char *from = room;
    for (int32_t i = 0; i < 8; ++i) if (!strncmp(from, compass[i], strlen(compass[i])) && strncmp(query, compass[i], strlen(compass[i]))) { from += strlen(compass[i]); break; }
    return from;
}
/* The names as they are compared: the own one, as it is typed, the English one, and the number of a road */
static order rank(const asked *a, om_find_kind kind, int32_t tier, double population, const char *name, const char *typed, const char *alt, const char *ref, const char *category,
    const char *place_words, bool region, double away) {
    const int32_t fit1 = fits(a, name), fit2 = fits(a, typed), fit3 = fits(a, alt), best = max(fit1, max(fit2, fit3));
    const bool big = kind == OM_FIND_PLACE && tier == 0;
    char bare[600];
    bool exact = best == 2, strong = best > 0 || (big && (all_words(a, 0, &name, 1) || (*typed && all_words(a, 0, &typed, 1)) || (*alt && all_words(a, 0, &alt, 1)))) ||
        (*ref && !strncmp(ref, a->canon, a->length)) || has_word(category, a->canon, a->length, true, false);
    if (*place_words && !exact) {
        /* "Springfield Illinois", "Main Street Clinton": a name, and after it where it is */
        const char *names[] = {name, typed, alt};
        for (int32_t i = 0; i < 3 && !exact; ++i) {
            if (!region) names[i] = without_compass(names[i], a->canon, bare, sizeof bare);
            const size_t n = strlen(names[i]);
            if (!n || n >= a->length || a->canon[n] != ' ' || memcmp(names[i], a->canon, n)) continue;
            int32_t words = 1;
            for (size_t k = 0; k < n; ++k) words += names[i][k] == ' ';
            exact = strong = all_words(a, words, &place_words, 1);
        }
    }
    const char *texts[] = {name, typed, alt, ref, category, region ? place_words : ""};
    order o = {.weak = strong ? 0 : all_words(a, 0, texts, 6) ? 1 : 2};
    const bool settlement = kind == OM_FIND_PLACE && tier <= 2;
    if (!settlement) { o.thing = 1; o.last = away + (exact ? 0 : 2); }          /* the street itself before what is at its corners */
    else if (a->wide) { o.second = (uint8_t)tier; o.third = !exact; o.last = -population; }
    else { o.second = (uint8_t)((tier >= 2) * 2 + !exact); o.third = (uint8_t)tier; o.last = away; }
    return o;
}

/* ---- The best so far ---- */
typedef struct kept { order o; om_hit hit; char *text; bool mixed; } kept;
typedef struct ranking { kept all[MOST_HITS + 1]; int32_t count, limit; bool changed; } ranking;
static bool same(const om_hit *a, const om_hit *b) {
    if (a->kind != b->kind || strcmp(a->name, b->name) || strcmp(a->category, b->category)) return false;
    if (a->kind != OM_FIND_PLACE && strcmp(a->within, b->within)) return false;
    if (a->kind == OM_FIND_STREET || a->kind == OM_FIND_WATER) return true;
    return kilometers(a->at.y, a->at.x, b->at.y, b->at.x) < (a->kind == OM_FIND_POI || a->kind == OM_FIND_TRANSIT ? .5 : 5);
}
/* Maps reach far beyond their borders, so the same town is in those of its neighbours too, and nothing says where it belongs.
   Of a country and its part, the part is named; of two parts of a country, the country; and otherwise nothing. */
static const char *both(const char *a, const char *b, bool *mixed) {
    const char *x = strrchr(a, ','), *y = strrchr(b, ',');
    const char *land_a = x ? x + 2 : a, *land_b = y ? y + 2 : b;
    if (!strcmp(a, b)) return a;
    if (*mixed || strcmp(land_a, land_b)) { const bool agree = !strcmp(land_a, land_b); *mixed = true; return agree ? land_a : ""; }
    if (!x || !y) return x ? a : b;
    *mixed = true;
    return land_a;
}
static bool offer(ranking *r, order o, const om_hit *found) {
    om_hit hit = *found, *h = &hit;
    char label[96];
    bool mixed = false;
    if (r->count == r->limit && !before(o, r->all[r->count - 1].o)) return true;
    for (int32_t i = 0; i < r->count; ++i) {
        if (!same(h, &r->all[i].hit)) continue;
        const order was = r->all[i].o;
        const bool alike = o.weak == was.weak && o.thing == was.thing && o.second == was.second && o.third == was.third;
        if (h->kind == OM_FIND_PLACE && alike) {
            mixed = r->all[i].mixed;
            snprintf(label, sizeof label, "%s", both(r->all[i].hit.within, h->within, &mixed));
            if (!strcmp(label, r->all[i].hit.within)) { r->all[i].mixed = mixed; return true; }
            h->within = label;
            o = was;
        } else if (!before(o, was)) return true;
        free(r->all[i].text);
        memmove(&r->all[i], &r->all[i + 1], (size_t)(r->count - i - 1) * sizeof *r->all);
        --r->count;
        break;
    }
    const char *in[] = {h->name, h->category, h->within, h->reference, h->detail};
    const char **out[] = {NULL, NULL, NULL, NULL, NULL};
    size_t n = 0;
    for (int32_t i = 0; i < 5; ++i) n += strlen(in[i]) + 1;
    kept k = {o, *h, malloc(n), mixed};
    if (!k.text) return false;
    out[0] = &k.hit.name; out[1] = &k.hit.category; out[2] = &k.hit.within; out[3] = &k.hit.reference; out[4] = &k.hit.detail;
    char *to = k.text;
    for (int32_t i = 0; i < 5; ++i) { const size_t l = strlen(in[i]) + 1; memcpy(to, in[i], l); *out[i] = to; to += l; }
    int32_t at = r->count;
    while (at > 0 && before(o, r->all[at - 1].o)) --at;
    memmove(&r->all[at + 1], &r->all[at], (size_t)(r->count - at) * sizeof *r->all);
    r->all[at] = k;
    if (++r->count > r->limit) free(r->all[--r->count].text);
    r->changed = true;
    return true;
}
static void forget(ranking *r) { for (int32_t i = 0; i < r->count; ++i) free(r->all[i].text); r->count = 0; }

/* A name in letters that not everybody reads is shown with the English one. */
static const char *readable(const char *name, const char *alt, char *room, size_t size) {
    if (!alt || !*alt) return name;
    for (const char *c = name; *c; ++c) if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z')) return name;
    snprintf(room, size, "%s (%s)", name, alt);
    return room;
}

typedef struct search { om_finder *f; asked a; ranking main, exact, nearest; om_stop stop; void *with; } search;
static int stopped(void *with) { const search *s = with; return s->stop && s->stop(s->with); }

typedef struct phrase { char text[256]; size_t length; } phrase;
typedef struct boost { double weight; om_point at; } boost;
static om_status in_towns(search *s, const region *r, const phrase *phrases, int32_t phrase_count, boost *boosts) {
    const unsigned char *p = r->towns, *end = p + r->towns_size;
    char words[5][32];
    asked *a = &s->a;
    for (int32_t i = 0; i < 5; ++i) om_category_words(town_categories[i], words[i], sizeof words[i]);
    /* A word that neither the region nor a kind of town has must be in the name. */
    const char *must = NULL;
    size_t must_length = 0;
    for (int32_t i = 0; i < a->count; ++i) {
        const bool last = i == a->count - 1 && a->lengths[i] >= 3;
        bool other = has_word(r->label_words, a->words[i], a->lengths[i], last, a->dense[i]);
        for (int32_t k = 0; k < 5; ++k) other |= has_word(words[k], a->words[i], a->lengths[i], last, a->dense[i]);
        if (!other && a->lengths[i] > must_length) { must = a->words[i]; must_length = a->lengths[i]; }
    }
    int32_t row = 0;
    for (p += sizeof(head); (size_t)(end - p) > sizeof(town);) {
        if (++row % 8192 == 0 && stopped(s)) return OM_STOPPED;
        town t;
        memcpy(&t, p, sizeof t);
        const char *text[5];
        const char *c = (const char *)p + sizeof t;
        if (t.length > (size_t)(end - p) - sizeof t || t.length < 5 || t.category > 4 || t.tier > 2) return OM_ERR_FORMAT;
        p += sizeof t + t.length;
        const char *const over = (const char *)p;
        bool whole = true;
        for (int32_t i = 0; i < 5; ++i) { text[i] = c; const char *z = c < over ? memchr(c, 0, (size_t)(over - c)) : NULL; if (!z) { whole = false; break; } c = z + 1; }
        if (!whole) return OM_ERR_FORMAT;
        for (int32_t i = 0; i < phrase_count; ++i) {
            if (*text[2] != *phrases[i].text || strcmp(text[2], phrases[i].text)) continue;
            const double weight = (t.tier == 0 ? 2e10 : t.tier == 1 ? 1e10 : 0) + t.population;
            boost b = {weight, {t.lon / 1e6, t.lat / 1e6}};
            for (int32_t k = 0; k < BOOSTED; ++k) if (b.weight > boosts[k].weight) { const boost x = boosts[k]; boosts[k] = b; b = x; }
        }
        if (must && !strstr(text[2], must) && !strstr(text[3], must) && !strstr(text[4], must)) continue;
        const char *texts[] = {text[2], text[3], text[4], words[t.category], r->label_words};
        if (!all_words(a, 0, texts, 5)) continue;
        const double lat = t.lat / 1e6, lon = t.lon / 1e6, away = kilometers(a->from.y, a->from.x, lat, lon);
        const order o = rank(a, OM_FIND_PLACE, t.tier, t.population, text[2], text[3], text[4], "", words[t.category], r->label_words, true, away);
        char shown[900];
        const om_hit h = {.kind = OM_FIND_PLACE, .at = {lon, lat}, .kilometers = away, .name = readable(text[0], text[1], shown, sizeof shown), .category = town_categories[t.category], .within = r->label, .reference = "", .detail = ""};
        if (!offer(&s->main, o, &h)) return OM_ERR_MEMORY;
    }
    return OM_OK;
}

static sqlite3 *database(om_finder *f, region *r, int32_t which) {
    const char *file = which ? r->extras : r->index;
    if (!r->db[which] && file && (r->db[which] = om_database(file)) != NULL) ++f->open;
    return r->db[which];
}
static void let_go(om_finder *f, region *r) {
    if (f->open <= KEPT_OPEN * 2) return;
    for (int32_t k = 0; k < 2; ++k) if (r->db[k]) { sqlite3_close(r->db[k]); r->db[k] = NULL; --f->open; }
}
static om_status ended(int got) { return got == SQLITE_DONE || got == SQLITE_ROW ? OM_OK : got == SQLITE_INTERRUPT ? OM_STOPPED : got == SQLITE_NOMEM ? OM_ERR_MEMORY : OM_ERR_IO; }
static const char *column(sqlite3_stmt *q, int i) { const char *s = (const char *)sqlite3_column_text(q, i); return s ? s : ""; }

/* `towns`: nothing but settlements, which the index finds by the words for them */
static om_status in_index(search *s, region *r, int32_t which, bool towns) {
    static const char *const kinds[] = {"place", "street", "poi", "transit", "water"};
    sqlite3 *db = database(s->f, r, which);
    if (!db) return which && !r->extras ? OM_OK : OM_ERR_IO;
    asked *a = &s->a;
    char match[sizeof a->match + 80];
    snprintf(match, sizeof match, towns ? "%s AND (\"city\" OR \"town\" OR \"village\" OR \"capital\")" : "%s", a->match);
    sqlite3_stmt *q = NULL;
    sqlite3_progress_handler(db, 2000, stopped, s);
    int got = sqlite3_prepare_v2(db, "SELECT e.name, e.kind, e.category, e.near, e.lat, e.lon, e.tier, e.population, e.reference, e.detail, e.alt_name "
        "FROM entries_fts f JOIN entries e ON e.id = f.rowid WHERE entries_fts MATCH ?1 LIMIT ?2", -1, &q, NULL);
    if (got == SQLITE_OK) { sqlite3_bind_text(q, 1, match, -1, SQLITE_TRANSIENT); sqlite3_bind_int(q, 2, MOST_ROWS); }
    om_status result = ended(got == SQLITE_OK ? SQLITE_ROW : got);
    while (result == OM_OK && (got = sqlite3_step(q)) == SQLITE_ROW) {
        if (stopped(s)) { result = OM_STOPPED; break; }
        int32_t kind = 2;
        for (int32_t i = 0; i < 5; ++i) if (!strcmp(column(q, 1), kinds[i])) kind = i;
        const int32_t tier = sqlite3_column_int(q, 6);
        if (towns && (kind != 0 || tier > 2)) continue;
        const char *name = column(q, 0), *alt = column(q, 10), *reference = column(q, 8), *category = column(q, 2);
        char canon[600], typed[600], alt_canon[600], ref[200], where[400], shown[900];
        om_canonical(name, false, canon, sizeof canon);
        om_canonical(name, true, typed, sizeof typed);
        if (!strcmp(canon, typed)) *typed = 0;
        om_canonical(alt, false, alt_canon, sizeof alt_canon);
        om_canonical(reference, false, ref, sizeof ref);
        om_canonical(kind ? column(q, 3) : "", false, where, sizeof where);
        const double lat = sqlite3_column_double(q, 4), lon = sqlite3_column_double(q, 5), away = kilometers(a->from.y, a->from.x, lat, lon);
        const order o = rank(a, (om_find_kind)kind, tier, sqlite3_column_double(q, 7), canon, typed, alt_canon, ref, category_words(a, category), kind ? where : r->label_words, !kind, away);
        const om_hit h = {.kind = (om_find_kind)kind, .at = {lon, lat}, .kilometers = away, .name = readable(name, alt, shown, sizeof shown), .category = category,
            .within = kind ? column(q, 3) : r->label, .reference = reference, .detail = column(q, 9)};
        if (!offer(&s->main, o, &h)) result = OM_ERR_MEMORY;
    }
    if (result == OM_OK) result = ended(got);
    sqlite3_finalize(q);
    sqlite3_progress_handler(db, 0, NULL, NULL);
    return result;
}

/* ---- House numbers: "101 N Main St Clinton" and "Hauptstraße 5" ---- */
typedef struct address { char number[24], key[24], rest[400], canon[512], match[4096]; bool after; long long wanted; } address;
static bool house_number(const char *s, size_t n, char *key, size_t size) {
    size_t digits = 0, k = 0;
    if (n < 1 || !(s[0] >= '0' && s[0] <= '9')) return false;
    for (size_t i = 0; i < n; ++i) {
        const char c = s[i] >= 'A' && s[i] <= 'Z' ? (char)(s[i] + 32) : s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z'))) continue;
        if (k + 1 >= size) return false;
        key[k++] = c;
    }
    key[k] = 0;
    while (key[digits] >= '0' && key[digits] <= '9') ++digits;
    return digits > 0 && digits <= 7 && k - digits <= 1;
}
static bool as_address(const char *query, address *a) {
    memset(a, 0, sizeof *a);
    query += strspn(query, " \t");
    size_t n = strlen(query);
    while (n && (query[n - 1] == ' ' || query[n - 1] == '\t')) --n;
    if (n >= sizeof a->rest) return false;
    size_t first = 0, last = n;
    while (first < n && query[first] != ' ') ++first;
    while (last > 0 && query[last - 1] != ' ') --last;
    if (first == n) return false;
    for (int32_t turn = 0; turn < 2; ++turn) {
        const char *number = turn ? query + last : query, *rest = turn ? query : query + first;
        const size_t length = turn ? n - last : first;
        size_t rest_length = turn ? last : n - first;
        if (length >= sizeof a->number || !house_number(number, length, a->key, sizeof a->key)) continue;
        while (rest_length && (rest[rest_length - 1] == ' ' || rest[rest_length - 1] == ',')) --rest_length;
        memcpy(a->rest, rest, rest_length);
        a->rest[rest_length] = 0;
        if (!om_match(a->rest, 8, a->match, sizeof a->match)) continue;
        memcpy(a->number, number, length);
        a->number[length] = 0;
        while (length && a->number[strlen(a->number) - 1] == ',') a->number[strlen(a->number) - 1] = 0;
        om_canonical(a->rest, false, a->canon, sizeof a->canon);
        a->after = turn;
        a->wanted = atoll(a->key);
        return true;
    }
    return false;
}
static om_status in_addresses(search *s, region *r, const address *a) {
    sqlite3 *db = r->extras ? database(s->f, r, 1) : NULL;
    if (!r->extras) return OM_OK;
    if (!db) return OM_ERR_IO;
    sqlite3_stmt *streets = NULL, *exact = NULL, *closest = NULL;
    sqlite3_progress_handler(db, 2000, stopped, s);
    int got = sqlite3_prepare_v2(db, "SELECT s.id, s.name, s.town, s.lat, s.lon FROM address_streets_fts f JOIN address_streets s ON s.id = f.rowid WHERE address_streets_fts MATCH ?1 LIMIT 4000", -1, &streets, NULL);
    if (got == SQLITE_OK) got = sqlite3_prepare_v2(db, "SELECT number, lat, lon FROM addresses WHERE street_id = ?1 AND key = ?2", -1, &exact, NULL);
    if (got == SQLITE_OK) got = sqlite3_prepare_v2(db, "SELECT number, lat, lon FROM addresses WHERE street_id = ?1 AND num >= 0 ORDER BY abs(num - ?2), num LIMIT 1", -1, &closest, NULL);
    om_status result = ended(got == SQLITE_OK ? SQLITE_ROW : got);
    if (result == OM_OK) sqlite3_bind_text(streets, 1, a->match, -1, SQLITE_TRANSIENT);
    while (result == OM_OK && (got = sqlite3_step(streets)) == SQLITE_ROW) {
        if (stopped(s)) { result = OM_STOPPED; break; }
        const sqlite3_int64 id = sqlite3_column_int64(streets, 0);
        const char *name = column(streets, 1), *town_name = column(streets, 2);
        sqlite3_reset(exact);
        sqlite3_bind_int64(exact, 1, id);
        sqlite3_bind_text(exact, 2, a->key, -1, SQLITE_TRANSIENT);
        sqlite3_stmt *q = exact;
        got = sqlite3_step(q);
        const bool listed = got == SQLITE_ROW;
        if (got == SQLITE_DONE && !a->after && !s->exact.count) {
            sqlite3_reset(q = closest);
            sqlite3_bind_int64(q, 1, id);
            sqlite3_bind_int64(q, 2, a->wanted);
            got = sqlite3_step(q);
        }
        if (got == SQLITE_DONE) continue;
        if (got != SQLITE_ROW) { result = ended(got); break; }
        char both[900], canon[1200], text[700], detail[120] = "";
        snprintf(both, sizeof both, "%s %s", name, town_name);
        om_canonical(both, false, canon, sizeof canon);
        asked like = {0};                                              /* only to compare */
        snprintf(like.canon, sizeof like.canon, "%s", a->canon);
        like.length = strlen(like.canon);
        const char *number = column(q, 0);
        const double lat = sqlite3_column_int64(q, 1) / 1e6, lon = sqlite3_column_int64(q, 2) / 1e6, away = kilometers(s->a.from.y, s->a.from.x, lat, lon);
        const order o = {.weak = !fits(&like, canon), .last = away};
        if (a->after) snprintf(text, sizeof text, "%s %s", name, number); else snprintf(text, sizeof text, "%s %s", number, name);
        if (!listed) snprintf(detail, sizeof detail, "%s is not listed; this is the nearest number", a->number);
        const om_hit h = {.kind = OM_FIND_ADDRESS, .at = {lon, lat}, .kilometers = away, .name = text, .category = "address", .within = town_name, .reference = "", .detail = detail};
        if (!offer(listed ? &s->exact : &s->nearest, o, &h)) result = OM_ERR_MEMORY;
    }
    if (result == OM_OK) result = ended(got);
    sqlite3_finalize(streets);
    sqlite3_finalize(exact);
    sqlite3_finalize(closest);
    sqlite3_progress_handler(db, 0, NULL, NULL);
    return result;
}

/* Polish streets are named without "ulica", but typed with it. */
static const char *without_prefix(const char *q) {
    static const char *const all[] = {"ul.", "ul ", "ulica "};
    q += strspn(q, " \t");
    for (int32_t i = 0; i < 3; ++i) {
        const size_t n = strlen(all[i]);
        if (!_strnicmp(q, all[i], n) && q[n + strspn(q + n, " \t")]) return q + n + strspn(q + n, " \t");
    }
    return q;
}
static int by_nearness(const void *a, const void *b) {
    const region *x = *(region *const *)a, *y = *(region *const *)b;
    if (x->group != y->group) return x->group - y->group;
    if (x->away != y->away) return x->away < y->away ? -1 : 1;
    return x->area < y->area ? -1 : x->area > y->area;
}
static void tell_all(const search *s, om_hits tell, void *with, bool done) {
    om_hit all[MOST_HITS];
    int32_t n = 0;
    const ranking *numbers = s->exact.count ? &s->exact : &s->nearest;
    for (int32_t i = 0; i < numbers->count && n < s->main.limit; ++i) all[n++] = numbers->all[i].hit;
    for (int32_t i = 0; i < s->main.count && n < s->main.limit; ++i) all[n++] = s->main.all[i].hit;
    tell(with, all, n, done);
}

om_status om_search(om_finder *f, const char *query, om_point near_degrees, bool wide, int32_t limit, om_hits tell, void *tell_with, om_stop stop, void *stop_with) {
    if (!f || !query || !tell || limit < 1 || limit > MOST_HITS || strlen(query) > 300) return OM_ERR_ARGUMENT;
    search *s = calloc(1, sizeof *s);
    region **turn = malloc(((size_t)f->count + 1) * sizeof *turn);
    address *number = malloc(sizeof *number);
    om_status result = s && turn && number ? OM_OK : OM_ERR_MEMORY, trouble = OM_OK;
    InterlockedIncrement(&f->searching);
    AcquireSRWLockExclusive(&f->lock);
    if (result == OM_OK) {
        s->f = f; s->stop = stop; s->with = stop_with;
        s->main.limit = s->exact.limit = s->nearest.limit = limit;
        asked *a = &s->a;
        a->from = near_degrees;
        a->wide = wide;
        query = without_prefix(query);
        om_canonical(query, false, a->canon, sizeof a->canon);
        a->length = strlen(a->canon);
        for (const char *c = a->canon; *c && a->count < 16;) {
            const size_t n = strcspn(c, " ");
            if (n && n < OM_WORD) { memcpy(a->words[a->count], c, n); a->lengths[a->count] = n; a->dense[a->count] = om_is_dense(a->words[a->count]); ++a->count; }
            c += n + (c[n] == ' ');
        }
        const bool any = om_match(query, 16, a->match, sizeof a->match) > 0 && a->count > 0, numbered = any && as_address(query, number);
        /* "main street clinton": regions with a Clinton come before others. */
        phrase phrases[PHRASES];
        int32_t phrase_count = 0;
        for (int32_t k = 1; k < a->count && k <= PHRASES / 2; ++k) for (int32_t side = 0; side < 2; ++side) {
            phrase *p = &phrases[phrase_count++];
            *p = (phrase){0};
            for (int32_t i = side ? a->count - k : 0, i1 = side ? a->count : k; i < i1 && p->length + a->lengths[i] + 2 < sizeof p->text; ++i) {
                if (p->length) p->text[p->length++] = ' ';
                memcpy(p->text + p->length, a->words[i], a->lengths[i] + 1);
                p->length += a->lengths[i];
            }
        }
        boost boosts[BOOSTED] = {{0}};
        for (int32_t i = 0; any && i < f->count && result == OM_OK; ++i) {
            f->regions[i].scanned = f->regions[i].towns != NULL;
            if (!f->regions[i].scanned) continue;
            const om_status got = in_towns(s, &f->regions[i], phrases, phrase_count, boosts);
            if (got == OM_ERR_FORMAT) trouble = got; else result = got;
        }
        ULONGLONG told = 0;
        if (result == OM_OK && s->main.count) { tell_all(s, tell, tell_with, false); s->main.changed = false; told = GetTickCount64(); }
        for (int32_t i = 0; i < f->count; ++i) {
            region *r = turn[i] = &f->regions[i];
            r->away = distance_to(r, near_degrees);
            r->group = r->away == 0 ? 0 : 2;
            for (int32_t k = 0; k < BOOSTED && r->group == 2; ++k)
                if (boosts[k].weight > 0 && boosts[k].at.x >= r->west && boosts[k].at.x <= r->east && boosts[k].at.y >= r->south && boosts[k].at.y <= r->north) r->group = 1;
        }
        qsort(turn, (size_t)f->count, sizeof *turn, by_nearness);
        for (int32_t i = 0; any && i < f->count && result == OM_OK; ++i) {
            region *r = turn[i];
            /* Nothing from here on can be among the best: it is too far away. Only settlements are listed however far they are. */
            const order nearest = {.thing = 1, .last = r->away};
            const bool full = s->main.count == limit && !before(nearest, s->main.all[limit - 1].o), far_off = r->group == 2 && full && (!numbered || s->exact.count == limit);
            if (far_off && r->scanned) continue;
            om_status got[3] = {OM_OK, OM_OK, OM_OK};
            if (numbered && !far_off) got[0] = in_addresses(s, r, number);
            if (!full || r->group != 2) { if (got[0] != OM_STOPPED) got[1] = in_index(s, r, 1, false); if (got[1] != OM_STOPPED) got[2] = in_index(s, r, 0, false); }
            else if (!r->scanned) got[2] = in_index(s, r, 0, true);
            let_go(f, r);
            for (int32_t k = 0; k < 3; ++k) { if (got[k] == OM_STOPPED || got[k] == OM_ERR_MEMORY) result = got[k]; else if (got[k] != OM_OK) trouble = got[k]; }
            if (result != OM_OK || !(s->main.changed || s->exact.changed || s->nearest.changed) || GetTickCount64() - told < 200) continue;
            tell_all(s, tell, tell_with, false);
            s->main.changed = s->exact.changed = s->nearest.changed = false;
            told = GetTickCount64();
        }
        if (result == OM_OK) { tell_all(s, tell, tell_with, true); result = trouble; }
        forget(&s->main); forget(&s->exact); forget(&s->nearest);
    }
    ReleaseSRWLockExclusive(&f->lock);
    InterlockedDecrement(&f->searching);
    free(s);
    free(turn);
    free(number);
    return result;
}
