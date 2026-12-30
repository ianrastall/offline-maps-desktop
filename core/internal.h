#ifndef OM_INTERNAL_H
#define OM_INTERNAL_H
#include "offline_maps.h"
#define OM_STYLE_NAMES
#include "style.inc"
#undef OM_STYLE_NAMES

/* ---- The style: style.inc has the tables ---- */
typedef struct om_stops { float base; int32_t count; struct { float zoom, value; } at[12]; } om_stops;
typedef struct om_condition { uint64_t kinds[3]; uint8_t must, no; uint8_t level; } om_condition;    /* bit k of kinds: kind k; bit 0: any other */
typedef struct om_rule {
    int32_t layer;
    bool line, outside;                  /* outside: only where no map is installed */
    uint32_t show;                       /* only when this is switched on */
    int32_t cap, first, count;           /* of the conditions, any of which will do; cap: 0 butt, 1 round, 2 square */
    float low, high;
    uint32_t color;
    float alpha, shift;
    om_stops width, opacity;
    int32_t dashes;
    float dash[4];
} om_rule;
extern const char *const om_layer_names[], *const om_kind_names[];
extern const om_condition om_conditions[];
extern const om_rule om_rules[];
float om_stop_value(const om_stops *s, float zoom, float otherwise);
bool  om_fits(const om_rule *r, int32_t kind, uint32_t flags, int32_t level);

/* ---- A vector tile ---- */
typedef struct om_unit { int16_t x, y; } om_unit;                      /* in the tile: 0 to 4096, and a little beyond */
typedef struct om_part { uint32_t first, count; } om_part;             /* of the points: a line, a ring or a point */
typedef struct om_feature {
    uint8_t type, kind, flags, level;                                  /* type: 1 point, 2 line, 3 area */
    bool inside;                                                       /* in a region that is installed (overview only) */
    bool airport;
    uint32_t first, count;                                             /* parts */
    int32_t name, ref;                                                 /* text, or -1 */
    float amount;                                                      /* population, area or rank */
} om_feature;
typedef struct om_tile {
    long volatile owners;
    struct { uint32_t first, count; } layers[OM_L_COUNT];              /* features */
    om_feature *features;   size_t feature_count;
    om_part *parts;         size_t part_count;
    om_unit *points;        size_t point_count;
    char *text;             size_t text_size;
    float *heights;                                                    /* of terrain, and then nothing else: OM_GROUND in a row, in metres */
} om_tile;
typedef struct om_id { char text[64]; } om_id;
/* A vector tile, packed with gzip or not. `overview`: its layers have other names, and `installed` (sorted) marks what is inside. */
om_status om_tile_read(const unsigned char *data, size_t size, bool overview, const om_id *installed, int32_t installed_count, om_tile **tile);
void      om_tile_drop(om_tile *t);
size_t    om_tile_weight(const om_tile *t);
/* A tile made by ourselves: its features come layer by layer. */
typedef struct om_builder { om_tile *t; size_t feature_room, part_room, point_room, text_room; } om_builder;
bool om_build(om_builder *b, int32_t layer, om_feature f, const om_unit *points, uint32_t count, const char *name);      /* one part; name: or NULL */

/* ---- Shops, sights and services (pois.c). A feature of that layer has the symbol + 1 as its kind and its grade as its level. ---- */
int32_t om_poi_find(const uint8_t *value, size_t n);                               /* 0: not one that is drawn */
void    om_poi_take(int32_t found, bool shop, bool religion, uint8_t *kind, uint8_t *grade);

/* ---- The regions on disk (map.c) ---- */
enum { OM_GROUND = 512, OM_GROUND_DEEPEST = 12, OM_CONTOURS_FROM = 10, OM_PLACES_FROM = 11, OM_POIS_FROM = 15 };
enum { OM_DEEPEST = 14, OM_OVERVIEW_DEEPEST = 7, OM_OVERVIEW_ONLY = 6, OM_FINE_BORDERS = 5, OM_MOST_REGIONS = 48 };
/* The tiles of a square, those of the regions first and the overview last. A deeper square gets the tile it lies in.
   The overview leaves out short pieces of borders when zoomed out, so with `fine` they come from smaller tiles. */
typedef struct om_found { om_tile *tile; bool overview, fine; int32_t z, x, y; } om_found;
typedef struct om_founds { om_found at[OM_MOST_REGIONS * 3 + 18]; int32_t count; om_status status; } om_founds;
void om_find(om_map *m, int32_t z, int32_t x, int32_t y, bool fine, uint32_t show, om_stop stop, void *with, om_founds *out);
/* The heights of a square of the world, or NULL. Drop it. */
om_tile *om_ground(om_map *m, int32_t z, int32_t x, int32_t y, om_status *s);
bool     om_has_ground(const om_map *m, int32_t z, int32_t x, int32_t y);
/* The regions whose terrain, or flood zones and lands, or places touch the view, in the order of their names. Returns how many. */
typedef enum om_source { OM_PART_MAP, OM_PART_TERRAIN, OM_PART_LAID, OM_PART_PLACES, OM_PARTS } om_source;
int32_t  om_laid(const om_map *m, om_view v, om_source what, const char **ids, int32_t most);
void om_founds_drop(om_founds *f);

/* ---- Coverage: how much of each pixel a shape takes (raster.c) ----
   Shapes that all turn the same way are added up, and what they cover together is painted in one go. */
typedef struct om_cover {
    float *cells;                        /* `width` + 2 in a row: the change from the pixel before */
    int32_t width, height, top, bottom;  /* rows that were touched */
    int32_t *left, *right;               /* of each row */
} om_cover;
bool om_cover_open(om_cover *c, int32_t width, int32_t height);
void om_cover_close(om_cover *c);
void om_cover_edge(om_cover *c, float x0, float y0, float x1, float y1);
void om_cover_paint(om_cover *c, uint32_t *pixels, size_t stride, uint32_t color, float alpha);      /* and empties it */
void om_paint_row_c(float *cells, uint32_t *pixels, int32_t count, uint32_t color, float alpha);
void om_paint_row_sse(float *cells, uint32_t *pixels, int32_t count, uint32_t color, float alpha);

/* ---- Heights (terrain.c) ---- */
om_status om_shade(om_map *m, om_square q, uint32_t *pixels, size_t stride);
om_status om_contours(om_map *m, int32_t z, int32_t x, int32_t y, bool feet, om_tile **tile);

/* ---- Words, for searching (words.c) ---- */
enum { OM_WORD = 64 };
bool    om_next_word(const char **p, bool typed, char *out, size_t size);          /* small, without marks; `typed`: with "ue" for "ü" */
struct UCaseMap;
void    om_lower(const struct UCaseMap *rules, const char *s, size_t n, char *out, size_t size);
void    om_canonical_stored(const struct UCaseMap *rules, const char *text, char *out, size_t size);       /* as Offline Maps writes it into an index */
void    om_canonical(const char *text, bool typed, char *out, size_t size);        /* all words, with one space between, and the short forms of "Street" and such */
bool    om_is_dense(const char *word);                                             /* in letters that are written without spaces */
int32_t om_match(const char *query, int32_t most, char *out, size_t size);         /* a query for the index; returns how many words */
void    om_category_words(const char *category, char *out, size_t size);           /* what it is called in many languages, as om_canonical */
const char *om_category_said(const char *category);                                /* the same as it is written */
size_t  om_expand(const char *text, char *out, size_t n, size_t size);             /* adds all words, and the other ways to write them, to n bytes of text */
int32_t om_offer_find(const char *id);                                             /* or -1 */
bool    om_offer_holds(int32_t i, const double degrees[4]);                        /* whether this lies within the region, generously */
void    om_terrain_credit(const char *id, char *out, size_t size);                 /* whose heights those of a region are */
void    om_region_label(const char *id, char *out, size_t size);                   /* "Illinois, USA" */

/* ---- Files ---- */
/* The files of a region, and its corners. `extras`: NULL if it has none */
void om_region_files(const om_map *m, int32_t i, const char **file, const char **extras, om_point *low, om_point *high);
struct sqlite3 *om_database(const char *file);                                     /* only to be read, or NULL */
const unsigned char *om_map_file(const char *file, size_t *size);                  /* NULL if there is none */
void om_unmap_file(const unsigned char *data);
bool om_write_file(const char *file, const void *data, size_t size);               /* all of it or nothing; makes the folder */
void om_remove_file(const char *file);
void om_now(char out[24]);                                                         /* 2026-12-31T23:59:59Z */
bool om_move_file(const char *from, const char *to);                               /* on the same disk; makes the folder */
void om_remove_files(const char *folder, const char *prefix);                      /* whose names begin like this */
/* A lossless WebP picture of this size, 0xAARRGGBB. free() it. */
om_status om_webp_read(const unsigned char *data, size_t size, int32_t width, int32_t height, uint32_t **out);
om_status om_gunzip(const unsigned char *data, size_t size, size_t limit, unsigned char **out, size_t *length);     /* free() the result */
unsigned char *om_read_file(const char *path, size_t limit, size_t *size);         /* ends with a 0 that is not counted; free() it */
typedef struct om_package om_package;                                             /* an MBTiles file, for one thread at a time */
om_package *om_package_open(const char *file, bool places);
void        om_package_close(om_package *p);
/* `y` counts from the north. Size 0: there is none. The bytes last until the next call. */
om_status   om_package_tile(om_package *p, int32_t zoom, int32_t x, int32_t y, const unsigned char **data, size_t *size);
/* Fuel and outdoor places, from a package opened for them: calls `found` for each within these degrees. */
typedef bool (*om_place_found)(void *with, const char *category, const char *name, double lon, double lat);
om_status   om_package_places(om_package *p, double west, double south, double east, double north, om_place_found found, void *with);
/* The names of the folders in a folder, sorted. free() the result. NULL without memory. */
om_id *om_list_folders(const char *folder, int32_t *count);
#endif
