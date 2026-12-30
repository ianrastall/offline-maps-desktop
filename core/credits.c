/* Whom to name on the map */
#include "internal.h"
#include "credits.inc"
#include <stdio.h>
#include <string.h>

static void more(char *to, size_t size, const char *before, const char *text) {
    const size_t n = strlen(to), b = *to ? strlen(before) : 0, t = strlen(text);
    if (n + b + t >= size) return;
    memcpy(to + n, before, b);
    memcpy(to + n + b, text, t + 1);
}
void om_terrain_credit(const char *id, char *out, size_t size) {
    *out = 0;
    more(out, size, "", "Terrain: Mapterhorn (mapterhorn.com/attribution)");
    for (size_t i = 0; i < sizeof made_of / sizeof *made_of; ++i) if (!strcmp(made_of[i].region, id)) for (int32_t k = 0; k < made_of[i].many; ++k) {
        char text[600];
        snprintf(text, sizeof text, "%s (%s)", sources[made_of[i].which[k]].producer, sources[made_of[i].which[k]].license);
        more(out, size, k ? "; " : ", from ", text);
    }
}
void om_credits(const om_map *map, om_view v, char *line, size_t line_size, char *full, size_t full_size) {
    if (!map || !line || !full || !line_size || !full_size) return;
    *line = *full = 0;
    const char *ids[1024];
    if (v.show & (OM_SHOW_SHADING | (v.zoom >= OM_CONTOURS_FROM ? OM_SHOW_CONTOURS : 0))) {
        const int32_t n = om_laid(map, v, OM_PART_TERRAIN, ids, 1024);
        enum { SOURCES = sizeof sources / sizeof *sources, SHORT = 6 };
        bool used[SOURCES] = {false};
        for (int32_t i = 0; i < n && i < 1024; ++i) {
            int32_t low = 0, high = sizeof made_of / sizeof *made_of;
            while (low < high) {
                const int32_t at = (low + high) / 2, c = strcmp(made_of[at].region, ids[i]);
                if (!c) { for (int32_t k = 0; k < made_of[at].many; ++k) used[made_of[at].which[k]] = true; break; }
                if (c < 0) low = at + 1; else high = at;
            }
        }
        if (n) {
            more(line, line_size, "", "Terrain: Mapterhorn");
            more(full, full_size, "", "Terrain: Mapterhorn (mapterhorn.com/attribution), from:");
        }
        /* Those with words that must be on the map come first and are never left out. */
        int32_t shown = 0, all = 0;
        for (int32_t i = 0; i < SOURCES; ++i) all += used[i];
        for (int32_t turn = 0; turn < 2; ++turn) for (int32_t i = 0; i < SOURCES; ++i) {
            if (!used[i] || (*sources[i].notice != 0) != !turn) continue;
            char text[600];
            snprintf(text, sizeof text, "%s (%s)", sources[i].producer, sources[i].license);
            more(full, full_size, "\n", text);
            if (turn && shown >= SHORT && all > SHORT + 1) continue;
            ++shown;
            if (turn) more(line, line_size, ", ", sources[i].name);
            else { snprintf(text, sizeof text, "%s (%s)", sources[i].name, sources[i].notice); more(line, line_size, ", ", text); }
        }
        if (all > shown) { char text[40]; snprintf(text, sizeof text, " and %d more", all - shown); more(line, line_size, "", text); }
    }
    if (v.show & (OM_SHOW_FLOOD | OM_SHOW_LANDS) && v.zoom >= OM_OVERVIEW_ONLY && om_laid(map, v, OM_PART_LAID, ids, 1)) {
        if (v.show & OM_SHOW_FLOOD && v.zoom >= om_shown_from(OM_SHOW_FLOOD)) { more(line, line_size, " · ", "Flood zones: FEMA"); more(full, full_size, "\n", "Flood zones: FEMA National Flood Hazard Layer (public domain)"); }
        if (v.show & OM_SHOW_LANDS) { more(line, line_size, " · ", "Public lands: USGS"); more(full, full_size, "\n", "Public lands: USGS PAD-US (public domain)"); }
    }
}
