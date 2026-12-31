/* A whole map: what lies in its files is replaced by the input, and it is drawn, named and searched. */
#include "internal.h"
#include <stdlib.h>
static const uint8_t *now;
static size_t now_size;
static int what;
om_status __wrap_om_package_tile(om_package *p, int32_t zoom, int32_t x, int32_t y, const unsigned char **data, size_t *size) {
    (void)p; (void)zoom; (void)x; (void)y;
    *data = now;
    *size = now_size;
    return OM_OK;
}
unsigned char *__real_om_read_file(const char *path, size_t limit, size_t *size);
unsigned char *__wrap_om_read_file(const char *path, size_t limit, size_t *size) {      /* active.json, record.json */
    const size_t n = strlen(path);
    if (what != 3 || now_size > limit || n < 5 || strcmp(path + n - 5, ".json") || (now_size && strstr(path, "active") && now[0] & 1)) return __real_om_read_file(path, limit, size);
    unsigned char *o = malloc(now_size + 1);
    memcpy(o, now, now_size);
    o[now_size] = 0;
    *size = now_size;
    return o;
}
static void measure(void *with, const om_label *l, float *w, float *h) { (void)with; *w = (float)strlen(l->text) * l->size * .5f; *h = l->size; }
int fuzz_one(const uint8_t *d, size_t n) {
    static uint32_t pixels[128 * 128];
    if (n < 4) return 0;
    uint8_t *own = malloc(n - 4 ? n - 4 : 1);
    memcpy(own, d + 4, n - 4);
    now = own; now_size = n - 4; what = d[0] & 3;
    om_map *m = NULL;
    if (om_open("content/world-overview.mbtiles", "tests/maps", &m) == OM_OK) {
        const om_point p = om_from_degrees(-105.28, 40.01);                             /* there are maps, terrain and lands here */
        const int32_t z = 9 + d[1] % 8, x = (int32_t)(p.x * (1 << z)), y = (int32_t)(p.y * (1 << z));
        const uint32_t show = d[2] | (uint32_t)(d[0] >> 2) << 8;
        om_draw(m, (om_square){z, x, y, 128, (float)z + .5f, .5f, show}, pixels, 128, NULL, NULL);
        om_labels *l = NULL;
        const om_view v = {p, z, 400, 300, show, 1};
        if (om_place_labels(m, v, measure, NULL, NULL, NULL, &l) == OM_OK) {
            size_t s = 0;
            for (int32_t i = 0; i < om_label_count(l); ++i) s += strlen(om_label_at(l, i)->text);
            volatile size_t kept = s; (void)kept;
        }
        om_labels_close(l);
        char line[64], full[300];
        om_credits(m, v, line, sizeof line, full, sizeof full);
        om_close(m);
    }
    free(own);
    return 0;
}
