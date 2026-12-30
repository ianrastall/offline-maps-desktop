/* core_test <overview> <maps> <folder to write to> */
#include "internal.h"
#include <math.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <windows.h>

static int failures;
#define EXPECT(good, what) do { if (!(good)) { ++failures; fprintf(stderr, "Not as expected, line %d: %s\n", __LINE__, what); } } while (0)
static uint32_t seed = 5;
static uint32_t dice(uint32_t n) { seed = seed * 1664525 + 1013904223; return (uint32_t)((uint64_t)seed * n >> 32); }

static void rows(void) {
    float a[72], b[72];
    uint32_t p[64], q[64];
    int32_t wrong = 0;
    for (int32_t turn = 0; turn < 20000; ++turn) {
        const int32_t n = 1 + (int32_t)dice(64);
        float sum = 0;
        for (int32_t i = 0; i < 72; ++i) {
            const float to = dice(3) ? sum : (float)((int32_t)dice(513) - 256) / 256;
            a[i] = b[i] = i < n ? to - sum : 0;
            sum = to;
        }
        for (int32_t i = 0; i < 64; ++i) p[i] = q[i] = 0xff000000u | dice(1 << 24);
        const uint32_t color = dice(1 << 24);
        const float alpha = dice(2) ? 1 : (float)dice(1000) / 1000;
        om_paint_row_c(a, p, n, color, alpha);
        om_paint_row_sse(b, q, n, color, alpha);
        wrong += memcmp(p, q, sizeof p) != 0 || memcmp(a, b, sizeof a) != 0;
    }
    EXPECT(!wrong, "SSE2 and plain C paint the same");
}

static double covered(const uint32_t *p, int32_t n) { double s = 0; for (int32_t i = 0; i < n; ++i) s += (p[i] & 0xff) / 255.0; return s; }
static void polygon(om_cover *c, const float (*v)[2], int32_t n) { for (int32_t i = 0; i < n; ++i) om_cover_edge(c, v[i][0], v[i][1], v[(i + 1) % n][0], v[(i + 1) % n][1]); }
static void cover(void) {
    static uint32_t p[100 * 100];
    om_cover c;
    EXPECT(om_cover_open(&c, 100, 100), "memory");
    /* What of a shape lies within the square, wherever its corners are */
    const struct { float v[4][2]; double area; } shapes[] = {
        {{{10.25f, 20.5f}, {30.75f, 20.5f}, {30.75f, 40}, {10.25f, 40}}, 20.5 * 19.5}, {{{-50, -50}, {150, -50}, {150, 150}, {-50, 150}}, 10000},
        {{{50, 10}, {400, 10}, {400, 60}, {50, 60}}, 2500}, {{{-300, 10}, {50, 10}, {50, 60}, {-300, 60}}, 2500}, {{{50, -100}, {200, 50}, {50, 200}, {-100, 50}}, 10000},
        {{{0, 0}, {200, 0}, {0, 200}, {0, 100}}, 10000}, {{{0, 0}, {100, 0}, {0, 100}, {0, 50}}, 5000}, {{{120, 0}, {300, 0}, {300, 90}, {120, 90}}, 0}};
    for (int32_t i = 0; i < 8; ++i) for (int32_t turned = 0; turned < 2; ++turned) {
        memset(p, 0, sizeof p);
        float v[4][2];
        for (int32_t k = 0; k < 4; ++k) memcpy(v[k], shapes[i].v[turned ? 3 - k : k], sizeof v[k]);
        polygon(&c, v, 4);
        om_cover_paint(&c, p, 100, 0xffffff, 1);
        const double got = covered(p, 10000);
        if (fabs(got - shapes[i].area) > 1.5) { EXPECT(false, "the area of a shape"); fprintf(stderr, "  shape %d: %.2f, not %.2f\n", i, got, shapes[i].area); }
    }
    memset(p, 0, sizeof p);
    om_cover_paint(&c, p, 100, 0xffffff, 1);
    EXPECT(covered(p, 10000) == 0, "nothing is left over");
    bool clean = true;
    for (int32_t i = 0; i < 108 * 100; ++i) clean &= c.cells[i] == 0;
    EXPECT(clean, "the cells are empty again");
    om_cover_close(&c);
}

/* A package of the small maps, such as "ad/" or "us-co/terrain/" */
static om_package *package_of(const char *maps, const char *folder, const char *name) {
    char file[600];
    snprintf(file, sizeof file, "%s/%sactive.json", maps, folder);
    size_t size = 0;
    char *text = (char *)om_read_file(file, 4096, &size);
    EXPECT(text && size, "active.json");
    if (!text) return NULL;
    char version[64] = "";
    sscanf(strstr(text, "\"version\": \"") + 12, "%63[^\"]", version);
    free(text);
    snprintf(file, sizeof file, "%s/%sversions/%s/%s", maps, folder, version, name);
    om_package *p = om_package_open(file, false);
    EXPECT(p, "the package opens");
    return p;
}
/* Broken tiles must be refused or read, but never read beyond their end. */
static void damage(const char *maps) {
    om_package *p = package_of(maps, "ad/", "package.mbtiles");
    if (!p) return;
    const unsigned char *data;
    size_t packed;
    EXPECT(om_package_tile(p, 12, 2065, 1512, &data, &packed) == OM_OK && packed > 1000, "a tile");
    unsigned char *open = NULL;
    size_t n = 0;
    EXPECT(om_gunzip(data, packed, 1 << 24, &open, &n) == OM_OK && n > packed, "unpacks");
    if (open) {
        om_tile *t;
        EXPECT(om_tile_read(open, n, false, NULL, 0, &t) == OM_OK && t && t->layers[OM_L_STREETS].count > 10, "streets in it");
        om_tile_drop(t);
        /* The copy ends where a page ends: one byte too far would be the end of the program. */
        SYSTEM_INFO info;
        GetSystemInfo(&info);
        const size_t page = info.dwPageSize, room = (n + page - 1) / page * page;
        unsigned char *guarded = VirtualAlloc(NULL, room + page, MEM_RESERVE, PAGE_NOACCESS);
        if (guarded && VirtualAlloc(guarded, room, MEM_COMMIT, PAGE_READWRITE)) {
            for (int32_t turn = 0; turn < 400; ++turn) {
                const size_t length = turn % 2 ? n : 1 + dice((uint32_t)n);
                unsigned char *at = guarded + room - length;
                memcpy(at, open, length);
                for (int32_t i = turn % 2 ? 1 + (int32_t)dice(8) : 0; i > 0; --i) at[dice((uint32_t)length)] = (unsigned char)dice(256);
                if (om_tile_read(at, length, false, NULL, 0, &t) == OM_OK) om_tile_drop(t);
            }
            VirtualFree(guarded, 0, MEM_RELEASE);
        }
        free(open);
    }
    om_package_close(p);
}

/* Pictures of heights: the same as Pillow reads, and damaged ones never read beyond their end. */
static void pictures(const char *maps) {
    om_package *p = package_of(maps, "us-co/terrain/", "terrain.mbtiles");
    if (!p) return;
    static const struct { int32_t z, x, y; uint32_t sum; } tiles[] = {{9, 106, 193, 0x10b3fcc5}, {10, 212, 387, 0xe4f29ec5}, {11, 425, 775, 0x6f93a6c5}, {12, 850, 1550, 0x1533e645}};
    const unsigned char *data = NULL;
    size_t n = 0;
    uint32_t *picture;
    for (int32_t i = 0; i < 4; ++i) {
        EXPECT(om_package_tile(p, tiles[i].z, tiles[i].x, tiles[i].y, &data, &n) == OM_OK && n > 1000, "heights are there");
        const om_status s = om_webp_read(data, n, OM_GROUND, OM_GROUND, &picture);
        EXPECT(s == OM_OK, "heights can be read");
        if (s != OM_OK) continue;
        uint32_t sum = 2166136261u;
        for (int32_t k = 0; k < OM_GROUND * OM_GROUND; ++k) sum = (sum ^ (picture[k] & 0xffffff)) * 16777619u;
        EXPECT(sum == tiles[i].sum, "the heights are right");
        free(picture);
    }
    EXPECT(om_webp_read(data, n, 256, 256, &picture) != OM_OK, "a picture of another size is refused");
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    const size_t page = info.dwPageSize, room = (n + page - 1) / page * page;
    unsigned char *guarded = VirtualAlloc(NULL, room + page, MEM_RESERVE, PAGE_NOACCESS);
    if (guarded && VirtualAlloc(guarded, room, MEM_COMMIT, PAGE_READWRITE)) {
        int32_t refused = 0;
        for (int32_t turn = 0; turn < 240; ++turn) {
            const size_t length = turn % 2 ? n : 1 + dice((uint32_t)n);
            unsigned char *at = guarded + room - length;
            memcpy(at, data, length);
            /* Half of the damage is at the beginning, where the codes are. */
            for (int32_t i = turn % 2 ? 1 + (int32_t)dice(6) : 0; i > 0; --i) at[dice(turn % 4 == 1 ? 400 : (uint32_t)length)] = (unsigned char)dice(256);
            if (om_webp_read(at, length, OM_GROUND, OM_GROUND, &picture) == OM_OK) free(picture); else ++refused;
        }
        EXPECT(refused >= 120, "what is cut off is refused");
        VirtualFree(guarded, 0, MEM_RELEASE);
    }
    om_package_close(p);
}

static uint32_t *draw(om_map *m, om_square q, om_status expected) {
    uint32_t *p = malloc((size_t)q.size * q.size * 4);
    if (!p) exit(3);
    const om_status s = om_draw(m, q, p, (size_t)q.size, NULL, NULL);
    if (s != expected) { EXPECT(false, "the result of drawing"); fprintf(stderr, "  %d, not %d\n", s, expected); }
    return p;
}
static bool always(void *with) { (void)with; return true; }

typedef struct work { om_map *map; const uint32_t *right; int32_t wrong; } work;
static const om_square town = {14, 8261, 6050, 256, 14, .5f};
static unsigned __stdcall draw_often(void *with) {
    work *w = with;
    for (int32_t i = 0; i < 4; ++i) {
        uint32_t *p = draw(w->map, town, OM_OK);
        w->wrong += memcmp(p, w->right, 256 * 256 * 4) != 0;
        free(p);
    }
    return 0;
}

/* The four quarters of a square show the same as the whole: nothing goes missing at an edge. */
static void quarters(om_map *m, om_square of, const uint32_t *whole, const char *what) {
    int32_t differ = 0;
    for (int32_t q = 0; q < 4; ++q) {
        uint32_t *part = draw(m, (om_square){15, of.x * 2 + q % 2, of.y * 2 + q / 2, 128, 14, .5f, of.show}, OM_OK);
        for (int32_t y = 0; y < 128; ++y) for (int32_t x = 0; x < 128; ++x) {
            const uint32_t a = part[y * 128 + x], b = whole[(y + q / 2 * 128) * 256 + x + q % 2 * 128];
            for (int32_t shift = 0; shift < 24; shift += 8) if (abs((int32_t)(a >> shift & 255) - (int32_t)(b >> shift & 255)) > 6) { ++differ; break; }
        }
        free(part);
    }
    if (differ > 60) { EXPECT(false, "quarters like the whole"); fprintf(stderr, "  %s: %d pixels differ\n", what, differ); }
}
static void drawing(const char *overview, const char *maps, om_map *m) {
    uint32_t *whole = draw(m, town, OM_OK);
    int32_t other = 0;
    for (int32_t i = 1; i < 256 * 256; ++i) other += whole[i] != whole[i - 1];
    EXPECT(other > 5000, "a town has streets");
    quarters(m, town, whole, "a town");
    /* From several threads, with nothing read yet */
    om_map *fresh;
    EXPECT(om_open(overview, maps, &fresh) == OM_OK, "opens again");
    work w[4];
    HANDLE t[4];
    for (int32_t i = 0; i < 4; ++i) { w[i] = (work){fresh, whole, 0}; t[i] = (HANDLE)_beginthreadex(NULL, 0, draw_often, &w[i], 0, NULL); }
    WaitForMultipleObjects(4, t, TRUE, INFINITE);
    for (int32_t i = 0; i < 4; ++i) { CloseHandle(t[i]); EXPECT(!w[i].wrong, "the same from every thread"); }
    om_close(fresh);
    free(whole);

    uint32_t *world = draw(m, (om_square){0, 0, 0, 256, 0, .5f}, OM_OK);
    int32_t sea = 0;
    for (int32_t i = 0; i < 256 * 256; ++i) sea += world[i] == 0xff0c1c2a;
    EXPECT(sea > 256 * 256 / 2 && sea < 256 * 256 * 4 / 5, "sea and land");
    uint32_t one;
    EXPECT(om_draw(m, town, world, 256, always, NULL) == OM_STOPPED, "stops when asked");
    EXPECT(om_draw(m, (om_square){3, 8, 0, 1, 3, 1}, &one, 1, NULL, NULL) == OM_ERR_ARGUMENT && om_draw(NULL, town, world, 256, NULL, NULL) == OM_ERR_ARGUMENT, "refuses nonsense");
    free(world);
}

static void measure(void *with, const om_label *l, float *w, float *h) { ++*(int32_t *)with; *w = (float)strlen(l->text) * l->size * .5f; *h = l->size * 1.3f; }
static void naming(om_map *m) {
    int32_t asked = 0;
    om_labels *l, *again;
    const om_view v = {om_from_degrees(1.5218, 42.5075), 14.5, 1200, 800};
    EXPECT(om_place_labels(m, v, measure, &asked, NULL, NULL, &l) == OM_OK, "names");
    bool suburb = false, street = false, inside = true, apart = true;
    const int32_t n = om_label_count(l);
    const double scale = 512 * pow(2, v.zoom);
    for (int32_t i = 0; i < n; ++i) {
        const om_label *a = om_label_at(l, i);
        suburb |= !strcmp(a->text, "La Comella");
        street |= a->kind == OM_LABEL_STREET && a->angle != 0;
        inside &= fabs((a->at.x - v.center.x) * scale) < 900 && fabs((a->at.y - v.center.y) * scale) < 600 && a->angle > -90.01f && a->angle <= 90.01f;
        for (int32_t k = 0; k < i; ++k) {
            const om_label *b = om_label_at(l, k);
            if (a->angle != 0 || b->angle != 0) continue;
            apart &= fabs((a->at.x - b->at.x) * scale) >= (a->width + b->width) / 2 || fabs((a->at.y - b->at.y) * scale) >= (a->height + b->height) / 2;
        }
    }
    EXPECT(suburb && street, "the town and its streets");
    EXPECT(inside, "names within the view and upright");
    EXPECT(apart, "no name on another");
    EXPECT(n > 20 && asked >= n, "enough names");
    EXPECT(om_place_labels(m, v, measure, &asked, NULL, NULL, &again) == OM_OK && om_label_count(again) == n, "the same names again");
    om_labels_close(again);
    /* The same place with other sizes: the text grows, the signs of roads with it, and still nothing is on top of another. */
    int32_t before = 0x7fffffff;
    for (int32_t step = 0; step < 3; ++step) {
        om_view w = v;
        w.text = step == 0 ? .8f : step == 1 ? 1.5f : 2;
        EXPECT(om_place_labels(m, w, measure, &asked, NULL, NULL, &again) == OM_OK, "names of another size");
        const int32_t many = om_label_count(again);
        int32_t both = 0;
        bool grown = true;
        apart = true;
        for (int32_t i = 0; i < many; ++i) {
            const om_label *a = om_label_at(again, i);
            for (int32_t k = 0; k < n; ++k) {
                const om_label *b = om_label_at(l, k);
                if (a->kind != b->kind || strcmp(a->text, b->text)) continue;
                ++both;
                grown &= fabsf(a->size - b->size * w.text) < .01f;
                break;
            }
            for (int32_t k = 0; k < i; ++k) {
                const om_label *b = om_label_at(again, k);
                if (a->angle == 0 && b->angle == 0) apart &= fabs((a->at.x - b->at.x) * scale) >= (a->width + b->width) / 2 || fabs((a->at.y - b->at.y) * scale) >= (a->height + b->height) / 2;
            }
        }
        EXPECT(both > 5 && grown, "as much larger as asked");
        EXPECT(apart && many > 5 && many <= before, "fewer fit, and none on another");
        before = many;
        om_labels_close(again);
    }
    om_view wrong = v;
    wrong.text = 9;
    EXPECT(om_place_labels(m, wrong, measure, &asked, NULL, NULL, &again) == OM_ERR_ARGUMENT, "refuses a nonsensical size");
    om_labels_close(l);
    EXPECT(om_place_labels(m, (om_view){v.center, 11, 900, 600}, measure, &asked, NULL, NULL, &l) == OM_OK && om_label_count(l) && !strcmp(om_label_at(l, 0)->text, "Andorra la Vella"), "the capital comes first");
    om_labels_close(l);
    EXPECT(om_place_labels(m, v, measure, &asked, always, NULL, &l) == OM_STOPPED && !l, "stops when asked");
    /* The world repeats: a view across the 180th meridian has names on both sides. */
    EXPECT(om_place_labels(m, (om_view){om_from_degrees(180, 20), 1.5, 1200, 900}, measure, &asked, NULL, NULL, &l) == OM_OK, "names of the Pacific");
    int32_t west = 0, east = 0;
    for (int32_t i = 0; i < om_label_count(l); ++i) { if (om_label_at(l, i)->at.x < 1) ++west; else ++east; }
    EXPECT(west && east, "on both sides");
    om_labels_close(l);
}

/* What is laid on the map, at the foot of the mountains west of Boulder */
static void laid(om_map *m) {
    static const struct { uint32_t show; const char *name; int32_t least; } layers[] = {{OM_SHOW_SHADING, "shading", 30000}, {OM_SHOW_CONTOURS, "contours", 3000}, {OM_SHOW_CONTOURS | OM_FEET, "contours in feet", 3000},
        {OM_SHOW_FLOOD, "flood zones", 1000}, {OM_SHOW_LANDS, "public lands", 3000}};
    om_square q = {14, 3400, 6201, 256, 14, .5f, 0};
    uint32_t *plain = draw(m, q, OM_OK), *meters = NULL;
    for (int32_t i = 0; i < 5; ++i) {
        q.show = layers[i].show;
        uint32_t *with = draw(m, q, OM_OK);
        int32_t changed = 0;
        for (int32_t k = 0; k < 256 * 256; ++k) changed += with[k] != plain[k];
        if (changed < layers[i].least) { EXPECT(false, "a layer is seen"); fprintf(stderr, "  %s: %d pixels\n", layers[i].name, changed); }
        quarters(m, q, with, layers[i].name);
        if (i == 2) EXPECT(meters && memcmp(with, meters, 256 * 256 * 4), "feet and meters have lines of their own");
        if (i == 1) meters = with; else free(with);
    }
    free(meters);
    /* Symbols and names are not in the squares, and what is not installed changes nothing. */
    q.show = OM_SHOW_OUTDOOR | OM_SHOW_FUEL | OM_FEET;
    uint32_t *same = draw(m, q, OM_OK);
    EXPECT(!memcmp(same, plain, 256 * 256 * 4), "places are not painted");
    free(same);
    free(plain);
    om_square bare = town;
    plain = draw(m, bare, OM_OK);
    bare.show = OM_SHOW_ALL;
    same = draw(m, bare, OM_OK);
    EXPECT(!memcmp(same, plain, 256 * 256 * 4), "nothing is laid on Andorra");
    free(same);
    free(plain);

    om_view v = {om_from_degrees(-105.283, 40.013), 15, 1100, 1100, OM_SHOW_ALL};
    const om_view andorra = {om_from_degrees(1.5218, 42.5075), 14, 800, 800, OM_SHOW_ALL}, high = {v.center, 5, 800, 800, OM_SHOW_ALL};
    EXPECT(om_available(m, v) == OM_SHOW_ALL && om_available(m, andorra) == (OM_SHOW_SHOPS | OM_SHOW_SIGHTS | OM_SHOW_SERVICES) && om_available(m, high) == OM_SHOW_ALL, "where there is something to lay on the map");
    int32_t asked = 0;
    for (int32_t turn = 0; turn < 3; ++turn) {
        static const uint32_t shows[] = {OM_SHOW_ALL, OM_SHOW_FUEL, 0};
        v.show = shows[turn];
        om_labels *l;
        EXPECT(om_place_labels(m, v, measure, &asked, NULL, NULL, &l) == OM_OK, "names with layers");
        int32_t symbols[OM_SYMBOL_COUNT] = {0}, lands = 0, heights = 0, wrong = 0;
        bool named = false, plainly = false;
        for (int32_t i = 0; i < om_label_count(l); ++i) {
            const om_label *a = om_label_at(l, i);
            if (a->kind == OM_LABEL_SYMBOL) ++symbols[a->symbol];
            if (a->kind == OM_LABEL_SYMBOL_NAME) { named |= !strcmp(a->text, "Circle K"); plainly |= !strcmp(a->text, "Toilets") || !strcmp(a->text, "Shelter"); }
            lands += a->kind == OM_LABEL_LAND;
            if (a->kind != OM_LABEL_HEIGHT) continue;
            /* "1,700 m" stands where the ground is that high. */
            int32_t thousands = 0, rest = 0;
            EXPECT(sscanf(a->text, "%d,%d m", &thousands, &rest) == 2, "the height as text");
            const double px = a->at.x * 4096 * OM_GROUND, py = a->at.y * 4096 * OM_GROUND;
            om_status s = OM_OK;
            om_tile *t = om_ground(m, 12, (int32_t)(px / OM_GROUND), (int32_t)(py / OM_GROUND), &s);
            if (!t) continue;
            ++heights;
            wrong += fabsf(t->heights[(int32_t)py % OM_GROUND * OM_GROUND + (int32_t)px % OM_GROUND] - (float)(thousands * 1000 + rest)) > 15;
            om_tile_drop(t);
        }
        const bool outdoor = symbols[OM_SYMBOL_WATER] && symbols[OM_SYMBOL_TOILETS] && symbols[OM_SYMBOL_SHELTER], fuel = symbols[OM_SYMBOL_FUEL] && symbols[OM_SYMBOL_CHARGING];
        EXPECT(outdoor == (turn == 0) && fuel == (turn < 2) && named == (turn < 2) && !plainly, "symbols, and the names of those that have one");
        EXPECT((lands > 0) == (turn == 0) && (heights > 0) == (turn == 0) && !wrong, "names of lands, and heights where they are");
        om_labels_close(l);
    }

    /* Shops, sights and services: each by itself, and more from nearer */
    static const uint32_t groups[] = {OM_SHOW_SHOPS, OM_SHOW_SIGHTS, OM_SHOW_SERVICES};
    int32_t before = 0;
    for (int32_t turn = 0; turn < 9; ++turn) {
        const om_view street = {om_from_degrees(-105.279, 40.0175), 14.9 + turn / 3 * 1.2, 900, 700, groups[turn % 3]};
        om_labels *l;
        EXPECT(om_place_labels(m, street, measure, &asked, NULL, NULL, &l) == OM_OK, "names with shops");
        int32_t of = 0, others = 0, here = 0, numbers = 0;                          /* here: on the ground that the nearest view shows */
        const double wide = 450 / (512 * pow(2, 17.3)), tall = 350 / (512 * pow(2, 17.3));
        for (int32_t i = 0; i < om_label_count(l); ++i) {
            const om_label *a = om_label_at(l, i);
            if (a->kind != OM_LABEL_SYMBOL) continue;
            numbers += *a->text && strspn(a->text, "0123456789") == strlen(a->text);
            if (om_symbol_layer(a->symbol) == street.show) ++of; else ++others;
            here += fabs(a->at.x - street.center.x) < wide && fabs(a->at.y - street.center.y) < tall;
        }
        EXPECT(!others && (turn < 3 ? !of : of > 0 || turn < 6), "only what is switched on, and not from far away");
        EXPECT(!numbers, "no house numbers for names");
        if (turn % 3 == 0) { EXPECT(turn < 6 || here > before, "more from nearer"); if (turn == 6) printf("shops on the same ground: %d, then %d\n", before, here); before = here; }
        om_labels_close(l);
    }
    uint8_t kind = 0, grade = 0;
    om_poi_take(om_poi_find((const uint8_t *)"memorial", 8), false, false, &kind, &grade);
    om_poi_take(om_poi_find((const uint8_t *)"place_of_worship", 16), false, false, &kind, &grade);
    om_poi_take(om_poi_find((const uint8_t *)"christian", 9), false, true, &kind, &grade);
    EXPECT(kind == OM_SYMBOL_CROSS + 1 && grade == 1, "a church rather than a memorial");
    kind = 0;
    om_poi_take(om_poi_find((const uint8_t *)"bench", 5), false, false, &kind, &grade);
    EXPECT(!kind, "no benches");
    om_poi_take(om_poi_find((const uint8_t *)"cheese", 6), true, false, &kind, &grade);
    EXPECT(kind == OM_SYMBOL_SHOP + 1 && grade == 2, "any other shop");

    char line[600], full[8000];
    v.show = OM_SHOW_ALL;
    om_credits(m, v, line, sizeof line, full, sizeof full);
    EXPECT(strstr(line, "Mapterhorn") && strstr(line, "USGS") && strstr(line, "FEMA") && strstr(full, "PAD-US") && strstr(full, "COPERNICUS"), "credits for what is seen");
    om_credits(m, andorra, line, sizeof line, full, sizeof full);
    EXPECT(!*line && !*full, "no credits for what is not there");
    v.show = 0;
    om_credits(m, v, line, sizeof line, full, sizeof full);
    EXPECT(!*line && !*full, "nor for what is switched off");
    v.show = OM_SHOW_ALL;
    char narrow[40], low[60];
    om_credits(m, v, narrow, sizeof narrow, low, sizeof low);
    EXPECT(strlen(narrow) < sizeof narrow && strlen(low) < sizeof low, "credits stay within their room");
}

static void folders(const char *overview, const char *scratch) {
    om_map *m = NULL;
    EXPECT(om_open(overview, NULL, &m) == OM_OK && om_region_count(m) == 0, "without a folder");
    om_close(m);
    EXPECT(om_open(overview, "C:/no such folder", &m) == OM_OK && om_region_count(m) == 0, "a folder that is not there");
    om_close(m);
    EXPECT(om_open("C:/no such file.mbtiles", NULL, &m) == OM_ERR_IO && !m, "no overview");
    /* A region that is damaged is told about, and the rest is drawn. */
    char path[600];
    const char *steps[] = {"", "/bad", "/bad/versions", "/bad/versions/v1", "/half", "/bad/terrain", "/bad/terrain/versions", "/bad/terrain/versions/t1", "/bad/extras", "/bad/extras/versions", "/bad/extras/versions/e1"};
    for (int32_t i = 0; i < 11; ++i) { snprintf(path, sizeof path, "%s%s", scratch, steps[i]); _mkdir(path); }
    const struct { const char *name, *text; } files[] = {{"bad/active.json", "{\"schema\":1,\"version\":\"v1\"}"}, {"half/active.json", "{\"schema\":1,\"version\":\"../../x\"}"},
        {"bad/versions/v1/record.json", "{\"metadata\":{\"bounds\":{\"west\":1.4,\"south\":42.4,\"east\":1.8,\"north\":42.7}}}"}, {"bad/versions/v1/package.mbtiles", "This is no map."},
        {"bad/terrain/active.json", "{\"version\":\"t1\"}"}, {"bad/terrain/versions/t1/record.json", "{\"bounds\":{\"west\":1.4,\"south\":42.4,\"east\":1.8,\"north\":42.7}}"}, {"bad/terrain/versions/t1/terrain.mbtiles", "These are no heights."},
        {"bad/extras/active.json", "{\"version\":\"e1\"}"}, {"bad/extras/versions/e1/record.json", "{}"}, {"bad/extras/versions/e1/extras.sqlite", "These are no places."}};
    for (int32_t i = 0; i < 10; ++i) {
        snprintf(path, sizeof path, "%s/%s", scratch, files[i].name);
        FILE *f = fopen(path, "wb");
        if (f) { fputs(files[i].text, f); fclose(f); }
    }
    EXPECT(om_open(overview, scratch, &m) == OM_OK && om_region_count(m) == 1 && !strcmp(om_region_id(m, 0), "bad"), "only what names its version");
    om_square all = town;
    free(draw(m, all, OM_ERR_IO));
    all.show = OM_SHOW_ALL;
    free(draw(m, all, OM_ERR_IO));
    om_close(m);
}

typedef struct findings { om_hit first; char name[200], within[200], detail[200]; int32_t count, turns; bool done; } findings;
static void keep(void *with, const om_hit *h, int32_t n, bool done) {
    findings *f = with;
    memset(f->name, 0, 600);
    ++f->turns;
    f->count = n;
    f->done = done;
    if (!n) return;
    f->first = h[0];
    snprintf(f->name, 200, "%s", h[0].name);
    snprintf(f->within, 200, "%s", h[0].within);
    snprintf(f->detail, 200, "%s", h[0].detail);
}
static findings find(om_finder *f, const char *query, bool wide) {
    findings all = {0};
    const om_status s = om_search(f, query, (om_point){-105.28, 40.013}, wide, 50, keep, &all, NULL, NULL);
    if (s != OM_OK || !all.done) { ++failures; fprintf(stderr, "Searching for %s: %d\n", query, s); }
    return all;
}
static bool canonical(const char *text, bool typed, const char *expected) {
    char out[300];
    om_canonical(text, typed, out, sizeof out);
    if (!strcmp(out, expected)) return true;
    fprintf(stderr, "%s, not %s\n", out, expected);
    return false;
}
static void words(void) {
    EXPECT(canonical("Prolongaci\u00f3n Av. Hidalgo", false, "prol av hidalgo"), "accents and short forms");
    EXPECT(canonical("M\u00fcnchen", false, "munchen") && canonical("M\u00fcnchen", true, "muenchen"), "with and without umlauts");
    EXPECT(canonical("N. Main Street", false, "n main st") && canonical("  \" OR * ", false, "or"), "signs part words");
    EXPECT(canonical("\u041c\u043e\u0441\u043a\u0432\u0430", false, "\u043c\u043e\u0441\u043a\u0432\u0430"), "small letters elsewhere");
    char match[4096];
    EXPECT(om_match("main st", 16, match, sizeof match) == 2 && !strcmp(match, "(\"main\") AND (\"st\"* OR \"street\"* OR \"saint\"*)"), match);
    EXPECT(om_match("\u4eac\u5e02\u671d", 16, match, sizeof match) == 2 && !strcmp(match, "(\"\u4eac\u5e02\") AND (\"\u5e02\u671d\"*)"), "pairs of Chinese letters");
    EXPECT(om_match("\" ( *", 16, match, sizeof match) == 0, "nothing to look for");
    om_category_words("fuel", match, sizeof match);
    EXPECT(strstr(match, "gasolinera") && strstr(match, "tankstelle"), "a gas station in other languages");
    om_region_label("us-il", match, sizeof match);
    EXPECT(!strcmp(match, "Illinois, USA"), match);
    om_region_label("mx", match, sizeof match);
    EXPECT(!strcmp(match, "Mexico"), match);
}
static void searching(const char *overview, const char *maps, const char *scratch) {
    om_map *m;
    om_finder *f = NULL;
    char lists[600];
    int32_t ready, all;
    snprintf(lists, sizeof lists, "%s/towns-%d", scratch, _getpid());
    EXPECT(om_open(overview, maps, &m) == OM_OK && om_finder_open(m, lists, &f) == OM_OK, "the finder opens");
    om_close(m);
    if (!f) return;
    /* Twice: before there are lists of towns, and with them */
    for (int32_t turn = 0; turn < 2; ++turn) {
        findings r = find(f, "boulder", false);
        EXPECT(!strcmp(r.name, "Boulder") && !strcmp(r.within, "Colorado, USA") && r.first.kind == OM_FIND_PLACE && r.first.kilometers < 5 && r.count > 5, "a town, and more");
        r = find(f, "ANDORRA la vel", false);
        EXPECT(!strcmp(r.name, "Andorra la Vella") && fabs(r.first.at.x - 1.52) < .02, "far away, by its beginning");
        if (turn) {
            r = find(f, "boulder colorado", true);
            EXPECT(!strcmp(r.name, "Boulder") && r.first.kind == OM_FIND_PLACE, "with its state");
        }
        r = find(f, "pearl st", false);
        EXPECT(!strncmp(r.name, "Pearl Street", 12) && r.first.kind == OM_FIND_STREET, "a street by its short form");
        r = find(f, "1500 pearl st boulder", false);
        EXPECT(!strcmp(r.name, "1500 Pearl Street") && r.first.kind == OM_FIND_ADDRESS && !*r.detail, "an address");
        r = find(f, "99999 pearl st", false);
        EXPECT(r.first.kind == OM_FIND_ADDRESS && strstr(r.detail, "99999 is not listed"), "a number that is not there");
        r = find(f, "toilettes", false);
        EXPECT(!strcmp(r.first.category ? r.name : "", "Toilets"), "a kind of place, in French");
        EXPECT(!find(f, "qqqxyzz", false).count && !find(f, "", false).count && !find(f, "\" * (", false).count, "nothing, and no harm done");
        if (turn) break;
        EXPECT(om_finder_learn(f, (om_point){0, 0}, always, NULL) == OM_STOPPED, "learning can be stopped");
        EXPECT(om_finder_learn(f, (om_point){0, 0}, NULL, NULL) == OM_OK, "the lists are made");
        om_finder_progress(f, &ready, &all);
        EXPECT(ready == 3 && all == 3, "of all regions");
    }
    findings none = {0};
    EXPECT(om_search(f, "boulder", (om_point){0, 0}, false, 50, keep, &none, always, NULL) == OM_STOPPED && !none.done, "a search can be stopped");
    om_finder_close(f);

    /* Damaged lists are made again rather than believed. */
    char pattern[700], file[1000];
    WIN32_FIND_DATAA found;
    snprintf(pattern, sizeof pattern, "%s/*.towns", lists);
    HANDLE h = FindFirstFileA(pattern, &found);
    int32_t files = 0;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            snprintf(file, sizeof file, "%s/%s", lists, found.cFileName);
            FILE *out = fopen(file, "r+b");
            if (out) { ++files; if (files == 1) { fseek(out, 40, SEEK_SET); for (int32_t i = 0; i < 400; ++i) fputc((int)dice(256), out); } else fputs("nonsense", out); fclose(out); }
        } while (FindNextFileA(h, &found));
        FindClose(h);
    }
    EXPECT(files == 3, "a list for each region");
    EXPECT(om_open(overview, maps, &m) == OM_OK && om_finder_open(m, lists, &f) == OM_OK && om_finder_learn(f, (om_point){0, 0}, NULL, NULL) == OM_OK, "damaged lists");
    om_close(m);
    none = (findings){0};
    om_search(f, "boulder", (om_point){-105.28, 40.013}, false, 50, keep, &none, NULL, NULL);
    EXPECT(none.done && !strcmp(none.name, "Boulder"), "and still it is found");
    om_finder_close(f);
    om_remove_files(lists, "ad+"); om_remove_files(lists, "es-"); om_remove_files(lists, "us-");
    EXPECT(_rmdir(lists) == 0, "nothing else was left behind");
}

int main(int n, char **a) {
    if (n != 4) return 2;
    const om_point p = om_to_degrees(om_from_degrees(-99.1919, 19.4367));
    EXPECT(fabs(p.x + 99.1919) < 1e-9 && fabs(p.y - 19.4367) < 1e-9, "there and back");
    rows();
    cover();
    words();
    damage(a[2]);
    pictures(a[2]);
    om_map *m;
    EXPECT(om_open(a[1], a[2], &m) == OM_OK && om_region_count(m) == 3, "the maps open");
    if (m) { drawing(a[1], a[2], m); naming(m); laid(m); }
    om_close(m);
    searching(a[1], a[2], a[3]);
    folders(a[1], a[3]);
    if (!failures) puts("Core as expected");
    return failures != 0;
}
