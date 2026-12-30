/* Maps from vector tiles on disk: reading, drawing and placing names. No GUI, no network; the map files are never written to.
   Positions are in the Mercator square: x from 0 (180 W) to 1 (180 E), y from 0 (85 N) to 1 (85 S). Text is UTF-8. */
#ifndef OFFLINE_MAPS_H
#define OFFLINE_MAPS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum om_status { OM_OK, OM_ERR_ARGUMENT, OM_ERR_MEMORY, OM_ERR_IO, OM_ERR_FORMAT, OM_STOPPED } om_status;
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
enum { OM_SHOW_SHADING = 1, OM_SHOW_CONTOURS = 2, OM_SHOW_FLOOD = 4, OM_SHOW_LANDS = 8, OM_SHOW_OUTDOOR = 16, OM_SHOW_FUEL = 32, OM_SHOW_ALL = 63, OM_FEET = 64 };

/* Draws one square of the world: column x and row y of 2^z. `size`: pixels across; `zoom`: for the style, z to z+1;
   `ratio`: pixels in a unit of the style. Pixels are 0xffRRGGBB. With `stop`, it is asked now and then whether to give up.
   OM_ERR_IO and OM_ERR_FORMAT: some of the map could not be read, and the rest was drawn. */
typedef bool (*om_stop)(void *with);
typedef struct om_square { int32_t z, x, y, size; float zoom, ratio; uint32_t show; } om_square;
om_status   om_draw(om_map *map, om_square what, uint32_t *pixels, size_t stride, om_stop stop, void *with);

typedef enum om_label_kind { OM_LABEL_PLACE, OM_LABEL_STREET, OM_LABEL_WATER, OM_LABEL_NUMBER, OM_LABEL_STOP, OM_LABEL_REGION, OM_LABEL_SHIELD,
    OM_LABEL_LAND, OM_LABEL_HEIGHT, OM_LABEL_SYMBOL, OM_LABEL_SYMBOL_NAME } om_label_kind;
typedef enum om_shield { OM_SHIELD_OTHER, OM_SHIELD_INTERSTATE, OM_SHIELD_US, OM_SHIELD_STATE, OM_SHIELD_MEX } om_shield;
typedef enum om_symbol { OM_SYMBOL_FUEL, OM_SYMBOL_CHARGING, OM_SYMBOL_SHELTER, OM_SYMBOL_WATER, OM_SYMBOL_CAMP, OM_SYMBOL_TOILETS, OM_SYMBOL_COUNT } om_symbol;
typedef struct om_label {
    om_point at;                         /* the middle of the text; x may lie beyond 0 to 1 where the world repeats */
    om_point dot;                        /* the place itself, if `dotted` */
    float width, height;                 /* as measured */
    float size, angle, opacity;          /* angle in degrees, clockwise */
    uint32_t color;                      /* 0xRRGGBB */
    om_label_kind kind;
    om_shield shield;
    om_symbol symbol;                    /* OM_LABEL_SYMBOL: `size` across, and no text */
    bool upper, dotted;
    const char *text;
} om_label;
typedef struct om_labels om_labels;

/* The names for a view, the most important first, none on top of another. Sizes are in units of the style.
   `measure` gives the room a text takes; the numbers of a text are the same for the same text, kind and size. */
typedef void (*om_measure)(void *with, const om_label *label, float *width, float *height);
typedef struct om_view { om_point center; double zoom; float width, height; uint32_t show; } om_view;
om_status       om_place_labels(om_map *map, om_view view, om_measure measure, void *measure_with, om_stop stop, void *stop_with, om_labels **labels);
int32_t         om_label_count(const om_labels *labels);
const om_label *om_label_at(const om_labels *labels, int32_t i);
void            om_labels_close(om_labels *labels);

/* Which layers have something installed in this view, however far it is zoomed out; and from which zoom on a layer is drawn */
uint32_t        om_available(const om_map *map, om_view view);
float           om_shown_from(uint32_t layer);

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

#ifdef __cplusplus
}
#endif
#endif
