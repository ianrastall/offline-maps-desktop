/* The archive of heights, as a server might send it: its header and directories */
#include "internal.h"
#include <stdio.h>
#include <stdlib.h>
typedef struct sent { const uint8_t *data; size_t size; int asked; } sent;
static om_status fetch(void *with, uint64_t from, uint32_t length, unsigned char *to) {
    sent *s = with;
    if (++s->asked > 200) return OM_ERR_IO;
    if (from > s->size || length > s->size - from) return OM_ERR_IO;
    memcpy(to, s->data + from, length);
    return OM_OK;
}
static bool stop(void *with) { return ((sent *)with)->asked > 200; }
int fuzz_one(const uint8_t *d, size_t n) {
    static char folder[300];
    if (!*folder) { snprintf(folder, sizeof folder, "%s\\om-fuzz-archive", getenv("TEMP")); }
    if (n < 8) return 0;
    uint8_t *own = malloc(n);
    memcpy(own, d, n);
    memcpy(own, "PMTiles\3", 8);
    sent s = {own, n, 0};
    const double area[4] = {-105.4, 39.9, -105.1, 40.1};
    uint64_t needed = 0;
    const om_archive a = {{"https://example.org/a.pmtiles", "\"1\"", NULL, "2026-12-30T00:00:00Z"}, n, fetch, &s};
    om_install_terrain(folder, "us-co", &a, area, 0, &needed, NULL, NULL, stop, &s);
    free(own);
    return 0;
}
