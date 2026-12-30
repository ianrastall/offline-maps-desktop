/* Looks at map folders and draws pictures without a window. */
#include "offline_maps.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shellapi.h>

static int usage(void) {
    fputs("offline-maps-cli <overview.mbtiles> <map folder or -> <command>\n"
          "  regions                                         the installed regions\n"
          "  picture <lon> <lat> <zoom> <width> <height> <ratio> <file.bmp> [<layers>]\n"
          "  learn <folder for lists of towns>\n"
          "  find <folder for lists> <words> <lon> <lat> <zoom> [<seconds>]\n"
          "  names <lon> <lat> <zoom> <width> <height> [<layers>]   what would be written on the map\n"
          "Layers, joined by commas: all, shading, contours, flood, lands, outdoor, fuel, shops, sights, services, feet\n", stderr);
    return 2;
}
static double now(void) {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return (double)t.QuadPart * 1000 / (double)f.QuadPart;
}
static void guess(void *with, const om_label *l, float *w, float *h) { (void)with; *w = (float)strlen(l->text) * l->size * .55f; *h = l->size * 1.3f; }

static bool save(const char *file, const uint32_t *p, int32_t w, int32_t h) {
    BITMAPFILEHEADER f = {.bfType = 0x4d42, .bfSize = 54 + (DWORD)w * h * 4, .bfOffBits = 54};
    BITMAPINFOHEADER i = {.biSize = 40, .biWidth = w, .biHeight = -h, .biPlanes = 1, .biBitCount = 32};
    FILE *out = fopen(file, "wb");
    if (!out) return false;
    const bool ok = fwrite(&f, 14, 1, out) == 1 && fwrite(&i, 40, 1, out) == 1 && fwrite(p, 4, (size_t)w * h, out) == (size_t)w * h;
    return fclose(out) == 0 && ok;
}

typedef struct timing { double from, most; } timing;
static bool late(void *with) { const timing *t = with; return t->most && now() - t->from > t->most; }
static void tell(void *with, const om_hit *h, int32_t n, bool done) {
    fprintf(stderr, "%d found after %.0f ms%s: %s\n", n, now() - ((timing *)with)->from, done ? ", all" : "", n ? h[0].name : "");
    for (int32_t i = 0; done && i < n; ++i) printf("%s\t%s\t%s\t%.1f km\t%s\t%s\n", h[i].name, h[i].category, h[i].within, h[i].kilometers, h[i].reference, h[i].detail);
}
static uint32_t layers(const char *text) {
    static const struct { const char *name; uint32_t show; } all[] = {{"all", OM_SHOW_ALL}, {"shading", OM_SHOW_SHADING}, {"contours", OM_SHOW_CONTOURS}, {"flood", OM_SHOW_FLOOD}, {"lands", OM_SHOW_LANDS},
        {"outdoor", OM_SHOW_OUTDOOR}, {"fuel", OM_SHOW_FUEL}, {"shops", OM_SHOW_SHOPS}, {"sights", OM_SHOW_SIGHTS}, {"services", OM_SHOW_SERVICES}, {"feet", OM_FEET}};
    uint32_t show = 0;
    for (const char *p = text; p && *p;) {
        const size_t n = strcspn(p, ",");
        for (int32_t i = 0; i < 8; ++i) if (strlen(all[i].name) == n && !strncmp(p, all[i].name, n)) show |= all[i].show;
        p += n + (p[n] == ',');
    }
    return show;
}

/* One picture, square by square */
static int picture(om_map *map, uint32_t show, double lon, double lat, double zoom, int32_t w, int32_t h, float ratio, const char *file) {
    const int32_t z = (int32_t)zoom;
    const int32_t size = (int32_t)lround(512 * ratio * pow(2, zoom - z));
    if (w < 1 || h < 1 || w > 16384 || h > 16384 || z < 0 || z > 20 || size < 1 || size > 4096) return usage();
    uint32_t *pixels = calloc((size_t)w * h, 4), *square = malloc((size_t)size * size * 4);
    if (!pixels || !square) { free(pixels); free(square); return 1; }
    const om_point c = om_from_degrees(lon, lat);
    const double across = (double)size * (1 << z), left = floor(c.x * across - w / 2.0), top = floor(c.y * across - h / 2.0);
    int failed = 0, n = 0;
    double slowest = 0;
    const double begun = now();
    for (int32_t y = (int32_t)floor(top / size); y * (double)size < top + h; ++y) for (int32_t x = (int32_t)floor(left / size); x * (double)size < left + w; ++x) {
        if (y < 0 || y >= 1 << z) continue;
        const int32_t column = ((x % (1 << z)) + (1 << z)) % (1 << z);
        const double t = now();
        if (om_draw(map, (om_square){z, column, y, size, (float)zoom, ratio, show}, square, (size_t)size, NULL, NULL) != OM_OK) ++failed;
        ++n;
        if (now() - t > slowest) slowest = now() - t;
        const int32_t px = (int32_t)(x * (double)size - left), py = (int32_t)(y * (double)size - top);
        for (int32_t row = py < 0 ? -py : 0; row < size && py + row < h; ++row) {
            const int32_t from = px < 0 ? -px : 0, to = px + size > w ? w - px : size;
            if (to > from) memcpy(pixels + (size_t)(py + row) * w + px + from, square + (size_t)row * size + from, (size_t)(to - from) * 4);
        }
    }
    printf("%d squares of %d pixels in %.0f ms, the slowest %.0f ms, %d with errors\n", n, size, now() - begun, slowest, failed);
    const bool ok = save(file, pixels, w, h);
    free(pixels);
    free(square);
    return ok ? failed != 0 : 1;
}

static int run(int n, char **a) {
    if (n == 4 && !strcmp(a[1], "index")) {
        const double t = now();
        const om_status made = om_make_index(a[2], "", a[3], NULL, NULL, NULL, NULL);
        fprintf(stderr, "%s in %.0f ms\n", made == OM_OK ? "Made" : "Failed", now() - t);
        return made != OM_OK;
    }
    if (n < 4) return usage();
    om_map *map;
    const double begun = now();
    const om_status s = om_open(a[1], strcmp(a[2], "-") ? a[2] : NULL, &map);
    if (s != OM_OK) { fprintf(stderr, "The overview could not be opened (%d).\n", s); return 1; }
    const double opened = now() - begun;
    int result = 2;
    if (!strcmp(a[3], "regions")) {
        for (int32_t i = 0; i < om_region_count(map); ++i) puts(om_region_id(map, i));
        fprintf(stderr, "%d regions, opened in %.0f ms\n", om_region_count(map), opened);
        result = 0;
    } else if (!strcmp(a[3], "picture") && (n == 11 || n == 12)) result = picture(map, n == 12 ? layers(a[11]) : 0, atof(a[4]), atof(a[5]), atof(a[6]), atoi(a[7]), atoi(a[8]), (float)atof(a[9]), a[10]);
    else if (!strcmp(a[3], "names") && (n == 9 || n == 10)) {
        om_labels *l;
        const double t = now();
        result = om_place_labels(map, (om_view){om_from_degrees(atof(a[4]), atof(a[5])), atof(a[6]), (float)atof(a[7]), (float)atof(a[8]), n == 10 ? layers(a[9]) : 0}, guess, NULL, NULL, NULL, &l) != OM_OK;
        const double took = now() - t;
        for (int32_t i = 0; i < om_label_count(l); ++i) {
            const om_label *x = om_label_at(l, i);
            const om_point p = om_to_degrees(x->at);
            printf("%d\t%.5f\t%.5f\t%.0f\t%s\n", (int)x->kind, p.x, p.y, x->angle, x->text);
        }
        fprintf(stderr, "%d names in %.0f ms\n", om_label_count(l), took);
        om_labels_close(l);
    } else if ((!strcmp(a[3], "learn") && n == 5) || (!strcmp(a[3], "find") && (n == 9 || n == 10))) {
        om_finder *f;
        const double t = now();
        if (om_finder_open(map, a[4], &f) == OM_OK) {
            const bool learn = n == 5;
            const om_point at = learn ? (om_point){-88, 40} : (om_point){atof(a[6]), atof(a[7])};
            timing with = {t, n == 10 ? atof(a[9]) * 1000 : 0};
            if (!learn) with.most = with.most ? with.most : 30000;
            result = om_finder_learn(f, at, late, &with) != OM_OK;
            int32_t ready, all;
            om_finder_progress(f, &ready, &all);
            fprintf(stderr, "%d of %d lists of towns, %.0f ms\n", ready, all, now() - t);
            with.from = now();
            if (!learn) result = om_search(f, a[5], at, atof(a[8]) < 6, 50, tell, &with, late, &with) != OM_OK;
            om_finder_close(f);
        }
    } else usage();
    om_close(map);
    return result;
}

int main(void) {
    int n = 0;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &n);
    char **a = wide ? calloc((size_t)n + 1, sizeof *a) : NULL;
    if (!a) return 1;
    for (int i = 0; i < n; ++i) {
        const int size = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, NULL, 0, NULL, NULL);
        a[i] = malloc((size_t)size + 1);
        if (!a[i]) return 1;
        WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, a[i], size, NULL, NULL);
    }
    SetConsoleOutputCP(CP_UTF8);
    const int result = run(n, a);
    for (int i = 0; i < n; ++i) free(a[i]);
    free(a);
    LocalFree(wide);
    return result;
}
