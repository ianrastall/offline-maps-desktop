/* Which shops, sights and services are drawn, as what, and from how close. What is not in the table is left out: benches, bins, hydrants. */
#include "internal.h"
#include <string.h>

typedef struct poi { const char *value; uint8_t symbol, grade; } poi;       /* the value of a key in OpenStreetMap; grade: 0 from zoom 15, 1 from 16, 2 from 17 */
#define P(value, symbol, grade) {value, OM_SYMBOL_##symbol, grade}
static const poi pois[] = {
    P("restaurant", RESTAURANT, 1), P("fast_food", RESTAURANT, 1), P("food_court", RESTAURANT, 1), P("cafe", CAFE, 1), P("ice_cream", CAFE, 2),
    P("bar", BAR, 1), P("pub", BAR, 1), P("biergarten", BAR, 1), P("nightclub", BAR, 1),
    P("supermarket", GROCERY, 0), P("marketplace", GROCERY, 0), P("convenience", GROCERY, 1), P("bakery", GROCERY, 1), P("butcher", GROCERY, 2), P("greengrocer", GROCERY, 2),
    P("general", GROCERY, 2), P("beverages", GROCERY, 2), P("alcohol", GROCERY, 2), P("mall", SHOP, 0), P("department_store", SHOP, 0),
    P("castle", SIGHT, 0), P("fort", SIGHT, 0), P("ruins", SIGHT, 0), P("monument", SIGHT, 0), P("archaeological_site", SIGHT, 0), P("battlefield", SIGHT, 0),
    P("museum", SIGHT, 0), P("attraction", SIGHT, 0), P("gallery", SIGHT, 1), P("arts_centre", SIGHT, 1), P("zoo", SIGHT, 0), P("theme_park", SIGHT, 0), P("water_park", SIGHT, 1),
    P("lighthouse", SIGHT, 0), P("windmill", SIGHT, 1), P("watermill", SIGHT, 1), P("stadium", SIGHT, 0), P("memorial", SIGHT, 2), P("artwork", SIGHT, 2), P("wayside_shrine", SIGHT, 2),
    P("viewpoint", VIEWPOINT, 0), P("theatre", THEATRE, 0), P("cinema", THEATRE, 1), P("place_of_worship", WORSHIP, 1),
    P("hotel", HOTEL, 1), P("motel", HOTEL, 1), P("hostel", HOTEL, 1), P("guest_house", HOTEL, 1), P("bed_and_breakfast", HOTEL, 1), P("alpine_hut", HOTEL, 0), P("chalet", HOTEL, 2),
    P("hospital", HOSPITAL, 0), P("clinic", HOSPITAL, 1), P("doctors", HOSPITAL, 2), P("dentist", HOSPITAL, 2), P("pharmacy", PHARMACY, 1), P("bank", BANK, 1), P("atm", BANK, 2),
    P("post_office", POST, 1), P("police", POLICE, 1), P("library", SCHOOL, 1), P("university", SCHOOL, 0), P("college", SCHOOL, 1), P("school", SCHOOL, 1),
    /* of a place of worship: what it is one of */
    P("christian", CROSS, 9), P("muslim", CRESCENT, 9), P("jewish", STAR_OF_DAVID, 9), P("buddhist", WHEEL, 9),
};
int32_t om_poi_find(const uint8_t *value, size_t n) {
    for (int32_t i = 0; i < (int32_t)(sizeof pois / sizeof *pois); ++i) if (strlen(pois[i].value) == n && !memcmp(pois[i].value, value, n)) return i + 1;
    return 0;
}
void om_poi_take(int32_t found, bool shop, bool religion, uint8_t *kind, uint8_t *grade) {
    const poi p = found ? pois[found - 1] : (poi){"", OM_SYMBOL_SHOP, 2};
    if (!found && !shop) return;
    if ((p.grade == 9) != religion) return;
    if (religion) { if (*kind == OM_SYMBOL_WORSHIP + 1) *kind = p.symbol + 1; return; }
    if (*kind && *grade <= p.grade) return;                            /* a church that is a monument as well is one of them */
    *kind = p.symbol + 1;
    *grade = p.grade;
}
uint32_t om_symbol_layer(om_symbol s) {
    return s == OM_SYMBOL_FUEL || s == OM_SYMBOL_CHARGING ? OM_SHOW_FUEL : s < OM_SYMBOL_RESTAURANT ? OM_SHOW_OUTDOOR : s < OM_SYMBOL_SIGHT ? OM_SHOW_SHOPS :
        s < OM_SYMBOL_HOTEL ? OM_SHOW_SIGHTS : OM_SHOW_SERVICES;
}
