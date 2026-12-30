/* Maps from vector tiles on disk: reading, drawing and placing names. No GUI, no network. The map files are never written to,
   except that the om_install_ functions put a new one in the place of an old one.
   Positions are in the Mercator square: x from 0 (180 W) to 1 (180 E), y from 0 (85 N) to 1 (85 S). Text is UTF-8. */
#ifndef OFFLINE_MAPS_H
#define OFFLINE_MAPS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum om_status { OM_OK, OM_ERR_ARGUMENT, OM_ERR_MEMORY, OM_ERR_IO, OM_ERR_FORMAT, OM_STOPPED, OM_ERR_BUSY, OM_ERR_SPACE } om_status;
typedef struct om_point { double x, y; } om_point;
typedef struct om_map om_map;

const char *om_version(void);
om_point    om_from_degrees(double lon, double lat);
om_point    om_to_degrees(om_point p);                    /* x: longitude, y: latitude */

/* `overview`: the map of the world that comes with the program. `folder`: the installed regions, or NULL.
   A folder that is not there is a map without regions. Everything below may be called from several threads. */
om_status   om_open(const char *overview, const char *folder, om_map **map);
void        om_close(om_map *map);
int32_t     om_region_count(const om_map *map);
const char *om_region_id(const om_map *map, int32_t i);

/* What else is laid on the map where it is installed, and whether heights are in feet */
enum { OM_SHOW_SHADING = 1, OM_SHOW_CONTOURS = 2, OM_SHOW_FLOOD = 4, OM_SHOW_LANDS = 8, OM_SHOW_OUTDOOR = 16, OM_SHOW_FUEL = 32,
    OM_FEET = 64, OM_SHOW_SHOPS = 128, OM_SHOW_SIGHTS = 256, OM_SHOW_SERVICES = 512, OM_SHOW_ALL = 1023 - OM_FEET };

/* Draws one square of the world: column x and row y of 2^z. `size`: pixels across; `zoom`: for the style, z to z+1;
   `ratio`: pixels in a unit of the style. Pixels are 0xffRRGGBB. With `stop`, it is asked now and then whether to give up.
   OM_ERR_IO and OM_ERR_FORMAT: some of the map could not be read, and the rest was drawn. */
typedef bool (*om_stop)(void *with);
typedef struct om_square { int32_t z, x, y, size; float zoom, ratio; uint32_t show; } om_square;
om_status   om_draw(om_map *map, om_square what, uint32_t *pixels, size_t stride, om_stop stop, void *with);

typedef enum om_label_kind { OM_LABEL_PLACE, OM_LABEL_STREET, OM_LABEL_WATER, OM_LABEL_NUMBER, OM_LABEL_STOP, OM_LABEL_REGION, OM_LABEL_SHIELD,
    OM_LABEL_LAND, OM_LABEL_HEIGHT, OM_LABEL_SYMBOL, OM_LABEL_SYMBOL_NAME } om_label_kind;
typedef enum om_shield { OM_SHIELD_OTHER, OM_SHIELD_INTERSTATE, OM_SHIELD_US, OM_SHIELD_STATE, OM_SHIELD_MEX } om_shield;
typedef enum om_symbol { OM_SYMBOL_FUEL, OM_SYMBOL_CHARGING, OM_SYMBOL_SHELTER, OM_SYMBOL_WATER, OM_SYMBOL_CAMP, OM_SYMBOL_TOILETS,
    OM_SYMBOL_RESTAURANT, OM_SYMBOL_CAFE, OM_SYMBOL_BAR, OM_SYMBOL_GROCERY, OM_SYMBOL_SHOP,
    OM_SYMBOL_SIGHT, OM_SYMBOL_VIEWPOINT, OM_SYMBOL_THEATRE, OM_SYMBOL_WORSHIP, OM_SYMBOL_CROSS, OM_SYMBOL_CRESCENT, OM_SYMBOL_STAR_OF_DAVID, OM_SYMBOL_WHEEL,
    OM_SYMBOL_HOTEL, OM_SYMBOL_HOSPITAL, OM_SYMBOL_PHARMACY, OM_SYMBOL_BANK, OM_SYMBOL_POST, OM_SYMBOL_POLICE, OM_SYMBOL_SCHOOL, OM_SYMBOL_COUNT } om_symbol;
typedef struct om_label {
    om_point at;                         /* the middle of the text; x may lie beyond 0 to 1 where the world repeats */
    om_point dot;                        /* the place itself, if `dotted` */
    float width, height;                 /* as measured */
    float size, angle, opacity;          /* angle in degrees, clockwise */
    uint32_t color;                      /* 0xRRGGBB */
    om_label_kind kind;
    om_shield shield;
    om_symbol symbol;                    /* OM_LABEL_SYMBOL: `size` across; the text is only its name, or "" */
    bool upper, dotted;
    const char *text;
} om_label;
typedef struct om_labels om_labels;

/* The names for a view, the most important first, none on top of another. Sizes are in units of the style.
   `measure` gives the room a text takes; the numbers of a text are the same for the same text, kind and size. */
typedef void (*om_measure)(void *with, const om_label *label, float *width, float *height);
/* `text`: how much larger than usual names are, .5 to 3; 0 is 1. Symbols stay as they are. */
typedef struct om_view { om_point center; double zoom; float width, height; uint32_t show; float text; } om_view;
om_status       om_place_labels(om_map *map, om_view view, om_measure measure, void *measure_with, om_stop stop, void *stop_with, om_labels **labels);
int32_t         om_label_count(const om_labels *labels);
const om_label *om_label_at(const om_labels *labels, int32_t i);
void            om_labels_close(om_labels *labels);

/* Which layers have something installed in this view, however far it is zoomed out; and from which zoom on a layer is drawn */
uint32_t        om_available(const om_map *map, om_view view);
float           om_shown_from(uint32_t layer);
uint32_t        om_symbol_layer(om_symbol symbol);        /* which layer it belongs to */

/* Whom to name for what is laid on the map in this view: `line` in short, `full` with the makers and their licences, one in a line.
   What does not fit is left out. */
void            om_credits(const om_map *map, om_view view, char *line, size_t line_size, char *full, size_t full_size);

/* Finding by name. `cache`: a folder of the caller, where lists of all cities, towns and villages are kept, since reading them from the
   maps takes minutes. om_finder_learn makes those that are missing, the nearest first, and may run beside searches: until it is done,
   settlements far away take longer to find. The map may be closed before the finder. */
typedef struct om_finder om_finder;
om_status   om_finder_open(const om_map *map, const char *cache, om_finder **finder);
void        om_finder_close(om_finder *finder);          /* after everything below has returned */
om_status   om_finder_learn(om_finder *finder, om_point near_degrees, om_stop stop, void *stop_with);
void        om_finder_progress(const om_finder *finder, int32_t *ready, int32_t *all);      /* regions */

typedef enum om_find_kind { OM_FIND_PLACE, OM_FIND_STREET, OM_FIND_POI, OM_FIND_TRANSIT, OM_FIND_WATER, OM_FIND_ADDRESS } om_find_kind;
typedef struct om_hit {
    om_find_kind kind;
    om_point at;                         /* in degrees */
    double kilometers;                   /* from where the search began */
    const char *name, *category;         /* category: "town", "hospital", "lake"; as in OpenStreetMap */
    const char *within;                  /* the nearest town; of a settlement: its region. This and what follows may be "" */
    const char *reference, *detail;      /* number of a road; opening hours and such */
} om_hit;
/* Every word must fit, and the last may be a beginning. What fits well comes first: towns before the rest, and what is near before what is far;
   with `wide`, towns by their size instead. `tell` gets the best so far again and again, and at last with `done`. One search runs at a time.
   OM_ERR_IO and OM_ERR_FORMAT: some of the regions could not be searched. */
typedef void (*om_hits)(void *with, const om_hit *hits, int32_t count, bool done);
om_status   om_search(om_finder *finder, const char *query, om_point near_degrees, bool wide, int32_t limit, om_hits tell, void *tell_with, om_stop stop, void *stop_with);

/* ---- Looking after the maps ----
   What can be had for a region: its map, and three things to go with it. OM_KIND_PLACES: addresses, fuel and outdoor places;
   OM_KIND_LANDS: flood zones and public lands. */
typedef enum om_kind { OM_KIND_MAP, OM_KIND_PLACES, OM_KIND_TERRAIN, OM_KIND_LANDS, OM_KINDS } om_kind;
/* `url`: of the map. `bytes`: about how large each kind is; 0: there is none. The corners in degrees, generously; the strings last forever. */
typedef struct om_offer { const char *id, *name, *country, *continent, *url; int64_t bytes[OM_KINDS]; double west, south, east, north; } om_offer;
int32_t     om_offer_count(void);
om_offer    om_offer_at(int32_t i);                       /* sorted by id */
bool        om_offer_fits(int32_t i, const double degrees[4]);       /* whether what goes from west, south to east, north is that of this region */

/* Who downloads or installs something of `folder` holds its lock meanwhile; Offline Maps does the same. OM_ERR_BUSY: somebody else does. */
typedef struct om_lock om_lock;
om_status   om_lock_region(const char *folder, const char *id, om_kind kind, om_lock **lock);
void        om_unlock_region(om_lock *lock);
/* <folder>/<id>, or for the other kinds <folder>/<id>/extras, terrain or overlays. A finished download is in its staging/package.part. */
void        om_kind_folder(const char *folder, const char *id, om_kind kind, char *out, size_t size);

/* These take the finished download, check that it is undamaged and of this region, and only then put it in the place of the one before.
   That one stays on disk until om_tidy_region. OM_ERR_FORMAT: not usable, and it was removed.
   Whatever goes wrong, the one before is still there and in use. */
typedef enum om_step { OM_STEP_CHECK, OM_STEP_INDEX, OM_STEP_LOAD } om_step;
typedef void (*om_progress)(void *with, om_step step, uint64_t done, uint64_t all);
typedef struct om_origin { const char *url, *etag, *last_modified, *downloaded_at; } om_origin;       /* as the server says it, or NULL; the time as 2026-12-31T23:59:59Z */
/* A map also gets its index for searching. `scratch`: a folder on a quick disk where that is made, or NULL. */
om_status   om_install_map(const char *folder, const char *id, const om_origin *from, const char *scratch, om_progress tell, void *with, om_stop stop, void *stop_with);
om_status   om_install_lands(const char *folder, const char *id, const om_origin *from, om_progress tell, void *with, om_stop stop, void *stop_with);
/* The file must have this checksum. `record`: what is written beside it, made from the one inside the file (see om_places_record). */
om_status   om_install_places(const char *folder, const char *id, const char *sha256, const char *record, om_progress tell, void *with, om_stop stop, void *stop_with);
bool        om_places_record(const char *file, char *out, size_t size);         /* JSON. false: not such a file, or one of another format */

/* Heights are cut out of one archive of the whole world (PMTiles), for what `area` touches (west, south, east, north).
   `fetch` gets a part of it: anything but OM_OK ends the work and is returned. What came is kept, and used the next time if the archive
   is still the same. OM_ERR_SPACE: `needed` says how much would have to be free, `spare` included. */
typedef om_status (*om_fetch)(void *with, uint64_t from, uint32_t length, unsigned char *to);
typedef struct om_archive { om_origin from; uint64_t length; om_fetch fetch; void *with; } om_archive;
om_status   om_install_terrain(const char *folder, const char *id, const om_archive *archive, const double area[4], uint64_t spare, uint64_t *needed,
                               om_progress tell, void *with, om_stop stop, void *stop_with);
bool        om_same_ground(const double a[4], const double b[4]);               /* whether both need the same heights */
/* Removes what was there before the present one. Returns how many are still there because a program has them open. */
int32_t     om_tidy_region(const char *folder, const char *id, om_kind kind);

/* Makes the index for searching a map, `out`. `sha256` of the map is noted in it. */
enum { OM_INDEX_SCHEMA = 4 };
om_status   om_make_index(const char *package, const char *sha256, const char *out, om_progress tell, void *with, om_stop stop, void *stop_with);

#ifdef __cplusplus
}
#endif
#endif
