/* Made by tools/style.py from the VersaTiles "colorful-dark" style as changed for Offline Maps (MIT, see NOTICE.md). */
#ifdef OM_STYLE_NAMES
enum { OM_L_OVERVIEW_WATER, OM_L_OVERVIEW_RIVERS, OM_L_OVERVIEW_BOUNDARIES, OM_L_OVERVIEW_ROADS, OM_L_OCEAN, OM_L_WATER_POLYGONS, OM_L_LAND, OM_L_SITES, OM_L_CONTOURS, OM_L_PUBLIC_LANDS, OM_L_FLOOD_ZONES, OM_L_WATER_LINES, OM_L_DAM_POLYGONS, OM_L_DAM_LINES, OM_L_PIER_POLYGONS, OM_L_PIER_LINES, OM_L_STREET_POLYGONS, OM_L_STREETS, OM_L_BUILDINGS, OM_L_BRIDGES, OM_L_AERIALWAYS, OM_L_FERRIES, OM_L_BOUNDARIES, OM_L_PLACE_LABELS, OM_L_STREET_LABELS, OM_L_STREET_LABELS_POINTS, OM_L_WATER_LINES_LABELS, OM_L_WATER_POLYGONS_LABELS, OM_L_STREETS_POLYGONS_LABELS, OM_L_ADDRESSES, OM_L_PUBLIC_TRANSPORT, OM_L_PUBLIC_LAND_LABELS, OM_L_STATIONS, OM_L_POIS, OM_L_OVERVIEW_PLACES, OM_L_OVERVIEW_LABELS, OM_L_COUNT };
enum { OM_K_NONE, OM_K_STATE, OM_K_COUNTRY, OM_K_INTERSTATE, OM_K_MOTORWAY, OM_K_GLACIER, OM_K_COMMERCIAL, OM_K_RETAIL, OM_K_INDUSTRIAL, OM_K_QUARRY, OM_K_RAILWAY, OM_K_GARAGES, OM_K_RESIDENTIAL, OM_K_FARMLAND, OM_K_FARMYARD, OM_K_GREENHOUSE_HORTICULTURE, OM_K_ORCHARD, OM_K_PLANT_NURSERY, OM_K_VINEYARD, OM_K_LANDFILL, OM_K_PARK, OM_K_VILLAGE_GREEN, OM_K_RECREATION_GROUND, OM_K_ALLOTMENTS, OM_K_GARDEN, OM_K_CEMETERY, OM_K_GRAVE_YARD, OM_K_MINIATURE_GOLF, OM_K_PLAYGROUND, OM_K_GOLF_COURSE, OM_K_BARE_ROCK, OM_K_SCREE, OM_K_SHINGLE, OM_K_FOREST, OM_K_GRASS, OM_K_GRASSLAND, OM_K_MEADOW, OM_K_WET_MEADOW, OM_K_HEATH, OM_K_SCRUB, OM_K_BEACH, OM_K_SAND, OM_K_BOG, OM_K_MARSH, OM_K_STRING_BOG, OM_K_SWAMP, OM_K_SPORTS_CENTRE, OM_K_UNIVERSITY, OM_K_COLLEGE, OM_K_SCHOOL, OM_K_HOSPITAL, OM_K_PARKING, OM_K_BICYCLE_PARKING, OM_K_MINOR, OM_K_MAJOR, OM_K_OPEN, OM_K_RESTRICTED, OM_K_CLOSED, OM_K_UNKNOWN, OM_K_FLOODWAY, OM_K_HIGH, OM_K_MODERATE, OM_K_LEVEE, OM_K_RIVER, OM_K_CANAL, OM_K_STREAM, OM_K_DITCH, OM_K_WATER, OM_K_RESERVOIR, OM_K_BASIN, OM_K_DOCK, OM_K_DAM, OM_K_PIER, OM_K_BREAKWATER, OM_K_GROYNE, OM_K_RUNWAY, OM_K_TAXIWAY, OM_K_PEDESTRIAN, OM_K_TRACK, OM_K_SERVICE, OM_K_LIVING_STREET, OM_K_UNCLASSIFIED, OM_K_BUSWAY, OM_K_BUS_GUIDEWAY, OM_K_TERTIARY, OM_K_SECONDARY, OM_K_PRIMARY, OM_K_TRUNK, OM_K_FOOTWAY, OM_K_STEPS, OM_K_PATH, OM_K_CYCLEWAY, OM_K_RAIL, OM_K_LIGHT_RAIL, OM_K_SUBWAY, OM_K_NARROW_GAUGE, OM_K_TRAM, OM_K_FUNICULAR, OM_K_MONORAIL, OM_K_CABLE_CAR, OM_K_GONDOLA, OM_K_GOODS, OM_K_CHAIR_LIFT, OM_K_DRAG_LIFT, OM_K_T_BAR, OM_K_J_BAR, OM_K_PLATTER, OM_K_ROPE_TOW, OM_K_CAPITAL, OM_K_STATE_CAPITAL, OM_K_CITY, OM_K_TOWN, OM_K_VILLAGE, OM_K_HAMLET, OM_K_SUBURB, OM_K_QUARTER, OM_K_NEIGHBOURHOOD, OM_K_FUEL, OM_K_CHARGING_STATION, OM_K_SHELTER, OM_K_DRINKING_WATER, OM_K_CAMP_SITE, OM_K_TOILETS, OM_K_STATION, OM_K_HALT, OM_K_AERODROME, OM_K_BUS_STOP, OM_K_TRAM_STOP, OM_K_MOTORWAY_JUNCTION, OM_K_COUNT };
enum { OM_F_TUNNEL = 1, OM_F_BRIDGE = 2, OM_F_LINK = 4, OM_F_SERVICE = 8, OM_F_BICYCLE = 16, OM_F_DISPUTED = 32, OM_F_MARITIME = 64 };
enum { OM_OVERVIEW_RULES = 6, OM_RULES = 221, OM_SHADING_RULE = 27 };
#else
const char *const om_layer_names[] = {"overview_water", "overview_rivers", "overview_boundaries", "overview_roads", "ocean", "water_polygons", "land", "sites", "contours", "public_lands", "flood_zones", "water_lines", "dam_polygons", "dam_lines", "pier_polygons", "pier_lines", "street_polygons", "streets", "buildings", "bridges", "aerialways", "ferries", "boundaries", "place_labels", "street_labels", "street_labels_points", "water_lines_labels", "water_polygons_labels", "streets_polygons_labels", "addresses", "public_transport", "public_land_labels", "stations", "pois", "overview_places", "overview_labels"};
const char *const om_kind_names[] = {"", "state", "country", "interstate", "motorway", "glacier", "commercial", "retail", "industrial", "quarry", "railway", "garages", "residential", "farmland", "farmyard", "greenhouse_horticulture", "orchard", "plant_nursery", "vineyard", "landfill", "park", "village_green", "recreation_ground", "allotments", "garden", "cemetery", "grave_yard", "miniature_golf", "playground", "golf_course", "bare_rock", "scree", "shingle", "forest", "grass", "grassland", "meadow", "wet_meadow", "heath", "scrub", "beach", "sand", "bog", "marsh", "string_bog", "swamp", "sports_centre", "university", "college", "school", "hospital", "parking", "bicycle_parking", "minor", "major", "open", "restricted", "closed", "unknown", "floodway", "high", "moderate", "levee", "river", "canal", "stream", "ditch", "water", "reservoir", "basin", "dock", "dam", "pier", "breakwater", "groyne", "runway", "taxiway", "pedestrian", "track", "service", "living_street", "unclassified", "busway", "bus_guideway", "tertiary", "secondary", "primary", "trunk", "footway", "steps", "path", "cycleway", "rail", "light_rail", "subway", "narrow_gauge", "tram", "funicular", "monorail", "cable_car", "gondola", "goods", "chair_lift", "drag_lift", "t-bar", "j-bar", "platter", "rope-tow", "capital", "state_capital", "city", "town", "village", "hamlet", "suburb", "quarter", "neighbourhood", "fuel", "charging_station", "shelter", "drinking_water", "camp_site", "toilets", "station", "halt", "aerodrome", "bus_stop", "tram_stop", "motorway_junction"};
const om_condition om_conditions[] = {
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 0, 0},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 0, 0},
    {{0x2ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x4ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 0, 0},
    {{0x18ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 0, 0},
    {{0x20ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0xc0ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x700ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x1800ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x7e000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x80000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x700000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x1800000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x6000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x38000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x1c0000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x200000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x3c00000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0xc000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x30000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x3c0000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x400000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x3800000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x4000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x18000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x20000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x40000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x80000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x100000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x200000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x400000000000001ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x80000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x100000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x200000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x400000000000001ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x800000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x1000000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x2000000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x4000000000000001ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x8000000000000000ull, 0x0ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x1ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x2ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x4ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x8ull, 0x0ull}, 0, 0, 0},
    {{0x8000000000000000ull, 0x0ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x70ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x80ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x80ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x700ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x700ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x1800ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x1000ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x800ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x1000ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x800ull, 0x0ull}, 0, 0, 0},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 0, 0},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x4000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x8000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x10000ull, 0x0ull}, 1, 0, 0},
    {{0x1000ull, 0x20000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0xc0000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 5, 0, 0},
    {{0x0ull, 0x600000ull, 0x0ull}, 5, 0, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 5, 0, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 5, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 1, 4, 0},
    {{0x0ull, 0x200000ull, 0x0ull}, 1, 4, 0},
    {{0x0ull, 0x400000ull, 0x0ull}, 1, 4, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 1, 4, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 1, 4, 0},
    {{0x0ull, 0x1000000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x2000000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x4000000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x8000000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x4000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x8000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x10000ull, 0x0ull}, 1, 0, 0},
    {{0x1000ull, 0x20000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0xc0000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 17, 0, 0},
    {{0x1000ull, 0x30000ull, 0x0ull}, 17, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 5, 0, 0},
    {{0x0ull, 0x600000ull, 0x0ull}, 5, 0, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 5, 0, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 5, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 1, 4, 0},
    {{0x0ull, 0x200000ull, 0x0ull}, 1, 4, 0},
    {{0x0ull, 0x400000ull, 0x0ull}, 1, 4, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 1, 4, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 1, 4, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 1, 8, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 9, 0, 0},
    {{0x0ull, 0x40000000ull, 0x0ull}, 1, 8, 0},
    {{0x0ull, 0x80000000ull, 0x0ull}, 1, 8, 0},
    {{0x0ull, 0x100000000ull, 0x0ull}, 1, 8, 0},
    {{0x0ull, 0x200000000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x400000000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 1, 8, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 9, 0, 0},
    {{0x0ull, 0x40000000ull, 0x0ull}, 1, 8, 0},
    {{0x0ull, 0x80000000ull, 0x0ull}, 1, 8, 0},
    {{0x0ull, 0x100000000ull, 0x0ull}, 1, 8, 0},
    {{0x0ull, 0x200000000ull, 0x0ull}, 1, 0, 0},
    {{0x0ull, 0x400000000ull, 0x0ull}, 1, 0, 0},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x4000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x8000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x10000ull, 0x0ull}, 0, 3, 0},
    {{0x1000ull, 0x20000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0xc0000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 4, 3, 0},
    {{0x0ull, 0x600000ull, 0x0ull}, 4, 3, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 4, 3, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 4, 3, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 0, 7, 0},
    {{0x0ull, 0x200000ull, 0x0ull}, 0, 7, 0},
    {{0x0ull, 0x400000ull, 0x0ull}, 0, 7, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 0, 7, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 0, 7, 0},
    {{0x0ull, 0x1000000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x2000000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x4000000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x8000000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x4000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x8000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x10000ull, 0x0ull}, 0, 3, 0},
    {{0x1000ull, 0x20000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0xc0000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 16, 3, 0},
    {{0x1000ull, 0x30000ull, 0x0ull}, 16, 3, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 4, 3, 0},
    {{0x0ull, 0x600000ull, 0x0ull}, 4, 3, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 4, 3, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 4, 3, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 0, 7, 0},
    {{0x0ull, 0x200000ull, 0x0ull}, 0, 7, 0},
    {{0x0ull, 0x400000ull, 0x0ull}, 0, 7, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 0, 7, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 0, 7, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 0, 11, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 8, 3, 0},
    {{0x0ull, 0x40000000ull, 0x0ull}, 0, 11, 0},
    {{0x0ull, 0x80000000ull, 0x0ull}, 0, 11, 0},
    {{0x0ull, 0x100000000ull, 0x0ull}, 0, 11, 0},
    {{0x0ull, 0x200000000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x400000000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0xff800000000ull, 0x0ull}, 0, 0, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 0, 11, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 8, 3, 0},
    {{0x0ull, 0x40000000ull, 0x0ull}, 0, 11, 0},
    {{0x0ull, 0x80000000ull, 0x0ull}, 0, 11, 0},
    {{0x0ull, 0x100000000ull, 0x0ull}, 0, 11, 0},
    {{0x0ull, 0x200000000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0x400000000ull, 0x0ull}, 0, 3, 0},
    {{0x0ull, 0xff800000000ull, 0x0ull}, 0, 0, 0},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 0, 0},
    {{0x0ull, 0x1000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x2000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0xc000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x4000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x8000ull, 0x0ull}, 2, 0, 0},
    {{0x1000ull, 0x30000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x600000ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 6, 0, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x200000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x400000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 2, 4, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x4000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x8000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x10000ull, 0x0ull}, 2, 0, 0},
    {{0x1000ull, 0x20000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0xc0000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x600000ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 6, 0, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x200000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x400000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 2, 4, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x1000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x2000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x4000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x8000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x4000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x8000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x10000ull, 0x0ull}, 2, 0, 0},
    {{0x1000ull, 0x20000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0xc0000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x2000ull, 0x0ull}, 18, 0, 0},
    {{0x1000ull, 0x30000ull, 0x0ull}, 18, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x600000ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 6, 0, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 6, 0, 0},
    {{0x0ull, 0x100000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x200000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x400000ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x800000ull, 0x0ull}, 2, 4, 0},
    {{0x10ull, 0x0ull, 0x0ull}, 2, 4, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 2, 8, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 10, 0, 0},
    {{0x0ull, 0x40000000ull, 0x0ull}, 2, 8, 0},
    {{0x0ull, 0x80000000ull, 0x0ull}, 2, 8, 0},
    {{0x0ull, 0x100000000ull, 0x0ull}, 2, 8, 0},
    {{0x0ull, 0x200000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x400000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 2, 8, 0},
    {{0x0ull, 0x30000000ull, 0x0ull}, 10, 0, 0},
    {{0x0ull, 0x40000000ull, 0x0ull}, 2, 8, 0},
    {{0x0ull, 0x80000000ull, 0x0ull}, 2, 8, 0},
    {{0x0ull, 0x100000000ull, 0x0ull}, 2, 8, 0},
    {{0x0ull, 0x200000000ull, 0x0ull}, 2, 0, 0},
    {{0x0ull, 0x400000000ull, 0x0ull}, 2, 0, 0},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 96, 2},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 32, 64, 2},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 96, 4},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 96, 2},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 32, 64, 2},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 0, 96, 4},
    {{0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull}, 64, 32, 2},
};
const om_rule om_rules[] = {
    {0, false, true, 0, 1, 0, 1, 0.0f, 99.0f, 0x0c1c2a, 1.0f, 0.0f, {1.0f, 1, {{0.0f, 1.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* overview water */
    {1, true, true, 0, 1, 1, 1, 0.0f, 99.0f, 0x162c40, 1.0f, 0.0f, {1.0f, 3, {{3.0f, 0.5f}, {7.0f, 1.2f}, {10.0f, 2.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* overview rivers */
    {2, true, true, 0, 0, 2, 1, 0.0f, 99.0f, 0x575770, 1.0f, 0.0f, {1.0f, 3, {{2.0f, 0.5f}, {7.0f, 1.0f}, {10.0f, 2.0f}}}, {1.0f, 0, {{0}}}, 4, {3.0f, 1.0f, 1.0f, 1.0f}},      /* overview boundaries */
    {2, true, false, 0, 1, 3, 1, 0.0f, 99.0f, 0x575770, 1.0f, 0.0f, {1.0f, 3, {{2.0f, 1.0f}, {7.0f, 2.0f}, {10.0f, 3.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* overview boundaries */
    {3, true, true, 0, 1, 4, 1, 0.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 3, {{4.0f, 0.5f}, {7.0f, 1.2f}, {10.0f, 2.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* overview roads */
    {3, true, true, 0, 1, 5, 1, 0.0f, 99.0f, 0x694710, 1.0f, 0.0f, {1.0f, 3, {{4.0f, 1.0f}, {7.0f, 2.0f}, {10.0f, 3.5f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* overview roads */
    {4, false, false, 0, 0, 6, 1, 0.0f, 99.0f, 0x0c1c2a, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* water-ocean */
    {5, false, false, 0, 0, 7, 1, 4.0f, 99.0f, 0x464646, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{4.0f, 0.0f}, {5.0f, 1.0f}}}, 0, {0}},      /* land-glacier */
    {6, false, false, 0, 0, 8, 1, 10.0f, 99.0f, 0x2e2829, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* land-commercial */
    {6, false, false, 0, 0, 9, 1, 10.0f, 99.0f, 0x2b271c, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* land-industrial */
    {6, false, false, 0, 0, 10, 1, 10.0f, 99.0f, 0x2b2826, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* land-residential */
    {6, false, false, 0, 0, 11, 1, 10.0f, 99.0f, 0x292d17, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* land-agriculture */
    {6, false, false, 0, 0, 12, 1, 10.0f, 99.0f, 0x3e3b2b, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* land-waste */
    {6, false, false, 0, 0, 13, 1, 11.0f, 99.0f, 0x383f1f, 0.5f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* land-park */
    {6, false, false, 0, 0, 14, 1, 11.0f, 99.0f, 0x383f1f, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* land-garden */
    {6, false, false, 0, 0, 15, 1, 13.0f, 99.0f, 0x31332f, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* land-burial */
    {6, false, false, 0, 0, 16, 1, 11.0f, 99.0f, 0x2b2f25, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* land-leisure */
    {6, false, false, 0, 0, 17, 1, 11.0f, 99.0f, 0x2a2922, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* land-rock */
    {6, false, false, 0, 0, 18, 1, 7.0f, 99.0f, 0x2b3b1d, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{7.0f, 0.0f}, {8.0f, 1.0f}}}, 0, {0}},      /* land-forest */
    {6, false, false, 0, 0, 19, 1, 11.0f, 99.0f, 0x2c3923, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* land-grass */
    {6, false, false, 0, 0, 20, 1, 11.0f, 99.0f, 0x2c3017, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* land-vegetation */
    {6, false, false, 0, 0, 21, 1, 10.0f, 99.0f, 0x2c2b14, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* land-sand */
    {6, false, false, 0, 0, 22, 1, 11.0f, 99.0f, 0x2a362f, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* land-wetland */
    {7, false, false, 0, 0, 23, 1, 14.0f, 99.0f, 0x292724, 0.149f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 0, {0}},      /* site-sportscentre */
    {7, false, false, 0, 0, 24, 1, 14.0f, 99.0f, 0x2b2b00, 0.125f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 0, {0}},      /* site-education */
    {7, false, false, 0, 0, 25, 1, 14.0f, 99.0f, 0xc75251, 0.102f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 0, {0}},      /* site-hospital */
    {7, false, false, 0, 0, 26, 1, 14.0f, 99.0f, 0x302e2d, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 0, {0}},      /* site-parking */
    {8, true, false, OM_SHOW_CONTOURS, 1, 27, 1, 9.0f, 99.0f, 0xa08a6a, 0.4f, 0.0f, {1.0f, 1, {{0.0f, 0.6f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* contours */
    {8, true, false, OM_SHOW_CONTOURS, 1, 28, 1, 9.0f, 99.0f, 0xa08a6a, 0.7f, 0.0f, {1.0f, 1, {{0.0f, 1.2f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* contours */
    {9, false, false, OM_SHOW_LANDS, 0, 29, 1, 0.0f, 99.0f, 0x2f9e44, 0.22f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* public_lands */
    {9, false, false, OM_SHOW_LANDS, 0, 30, 1, 0.0f, 99.0f, 0xd9a400, 0.22f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* public_lands */
    {9, false, false, OM_SHOW_LANDS, 0, 31, 1, 0.0f, 99.0f, 0x868e96, 0.22f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* public_lands */
    {9, false, false, OM_SHOW_LANDS, 0, 32, 1, 0.0f, 99.0f, 0xadb5bd, 0.22f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* public_lands */
    {9, true, false, OM_SHOW_LANDS, 0, 33, 1, 9.0f, 99.0f, 0x2f9e44, 0.7f, 0.0f, {1.0f, 2, {{9.0f, 0.5f}, {14.0f, 1.5f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* public_lands */
    {9, true, false, OM_SHOW_LANDS, 0, 34, 1, 9.0f, 99.0f, 0xd9a400, 0.7f, 0.0f, {1.0f, 2, {{9.0f, 0.5f}, {14.0f, 1.5f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* public_lands */
    {9, true, false, OM_SHOW_LANDS, 0, 35, 1, 9.0f, 99.0f, 0x868e96, 0.7f, 0.0f, {1.0f, 2, {{9.0f, 0.5f}, {14.0f, 1.5f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* public_lands */
    {9, true, false, OM_SHOW_LANDS, 0, 36, 1, 9.0f, 99.0f, 0xadb5bd, 0.7f, 0.0f, {1.0f, 2, {{9.0f, 0.5f}, {14.0f, 1.5f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* public_lands */
    {10, false, false, OM_SHOW_FLOOD, 0, 37, 1, 0.0f, 99.0f, 0x1c4fa0, 0.4f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* flood_zones */
    {10, false, false, OM_SHOW_FLOOD, 0, 38, 1, 0.0f, 99.0f, 0x2f7fd8, 0.28f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* flood_zones */
    {10, false, false, OM_SHOW_FLOOD, 0, 39, 1, 0.0f, 99.0f, 0x74b4f0, 0.16f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* flood_zones */
    {10, false, false, OM_SHOW_FLOOD, 0, 40, 1, 0.0f, 99.0f, 0x9aa8c8, 0.16f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* flood_zones */
    {11, true, false, 0, 1, 41, 1, 9.0f, 99.0f, 0x162c40, 1.0f, 0.0f, {1.2f, 2, {{10.0f, 0.8f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* water-river */
    {11, true, false, 0, 1, 42, 1, 9.0f, 99.0f, 0x162c40, 1.0f, 0.0f, {1.3f, 2, {{13.0f, 0.5f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* water-canal */
    {11, true, false, 0, 1, 43, 1, 14.0f, 99.0f, 0x162c40, 1.0f, 0.0f, {1.3f, 2, {{13.0f, 0.5f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* water-stream */
    {11, true, false, 0, 1, 44, 1, 14.0f, 99.0f, 0x162c40, 1.0f, 0.0f, {1.3f, 2, {{13.0f, 0.5f}, {20.0f, 2.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* water-ditch */
    {5, false, false, 0, 0, 45, 1, 4.0f, 99.0f, 0x0c1c2a, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{4.0f, 0.0f}, {5.0f, 1.0f}}}, 0, {0}},      /* water-area */
    {5, false, false, 0, 0, 46, 1, 4.0f, 99.0f, 0x0c1c2a, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{4.0f, 0.0f}, {5.0f, 1.0f}}}, 0, {0}},      /* water-area-river */
    {5, false, false, 0, 0, 47, 1, 4.0f, 99.0f, 0x0c1c2a, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{4.0f, 0.0f}, {5.0f, 1.0f}}}, 0, {0}},      /* water-area-small */
    {12, false, false, 0, 0, 48, 1, 12.0f, 99.0f, 0x282725, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* water-dam-area */
    {13, true, false, 0, 1, 49, 1, 12.0f, 99.0f, 0x0c1c2a, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 0.0f}, {13.0f, 1.0f}, {16.0f, 4.0f}, {18.0f, 18.0f}, {20.0f, 90.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* water-dam */
    {14, false, false, 0, 0, 50, 1, 12.0f, 99.0f, 0x282725, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* water-pier-area */
    {15, true, false, 0, 1, 51, 1, 12.0f, 99.0f, 0x282725, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 0.0f}, {13.0f, 1.0f}, {16.0f, 4.0f}, {18.0f, 18.0f}, {20.0f, 90.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* water-pier */
    {16, false, false, 0, 0, 52, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* airport-area */
    {17, true, false, 0, 0, 53, 1, 13.0f, 99.0f, 0x353432, 1.0f, 0.0f, {1.0f, 6, {{13.0f, 0.0f}, {14.0f, 2.0f}, {15.0f, 10.0f}, {16.0f, 14.0f}, {18.0f, 20.0f}, {20.0f, 40.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* airport-taxiway:outline */
    {17, true, false, 0, 0, 54, 1, 11.0f, 99.0f, 0x353432, 1.0f, 0.0f, {1.0f, 9, {{11.0f, 0.0f}, {12.0f, 6.0f}, {13.0f, 9.0f}, {14.0f, 16.0f}, {15.0f, 24.0f}, {16.0f, 40.0f}, {17.0f, 100.0f}, {18.0f, 160.0f}, {20.0f, 300.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* airport-runway:outline */
    {17, true, false, 0, 0, 55, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 8.0f}, {16.0f, 12.0f}, {18.0f, 18.0f}, {20.0f, 36.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* airport-taxiway */
    {17, true, false, 0, 0, 56, 1, 11.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 9, {{11.0f, 0.0f}, {12.0f, 5.0f}, {13.0f, 8.0f}, {14.0f, 14.0f}, {15.0f, 22.0f}, {16.0f, 38.0f}, {17.0f, 98.0f}, {18.0f, 158.0f}, {20.0f, 298.0f}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* airport-runway */
    {18, false, false, 0, 0, 57, 1, 14.0f, 99.0f, 0x393734, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 0, {0}},      /* building:outline */
    {18, false, false, 0, 0, 58, 1, 14.0f, 99.0f, 0x312c27, 1.0f, -2.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 0, {0}},      /* building */
    {16, false, false, 0, 0, 59, 1, 12.0f, 99.0f, 0x3f3f3e, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-pedestrian-zone */
    {17, true, false, 0, 1, 60, 1, 13.0f, 99.0f, 0x2f2e2c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 2.0f}, {16.0f, 4.0f}, {18.0f, 18.0f}, {19.0f, 48.0f}, {20.0f, 96.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-track:outline */
    {17, true, false, 0, 1, 61, 1, 13.0f, 99.0f, 0x2f2e2c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 2.0f}, {16.0f, 4.0f}, {18.0f, 14.0f}, {19.0f, 22.0f}, {20.0f, 33.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-pedestrian:outline */
    {17, true, false, 0, 1, 62, 1, 13.0f, 99.0f, 0x343331, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 32.0f}, {20.0f, 48.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-service:outline */
    {17, true, false, 0, 1, 63, 1, 13.0f, 99.0f, 0x2f2e2c, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-livingstreet:outline */
    {17, true, false, 0, 1, 64, 1, 12.0f, 99.0f, 0x2f2e2c, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-minor:outline */
    {17, true, false, 0, 1, 65, 1, 12.0f, 99.0f, 0x343331, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 32.0f}, {20.0f, 48.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-bus:outline */
    {17, true, false, 0, 1, 66, 1, 13.0f, 99.0f, 0x2f2e2c, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-tertiary-link:outline */
    {17, true, false, 0, 1, 67, 1, 13.0f, 99.0f, 0x442d13, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-arterial-link:outline */
    {17, true, false, 0, 1, 68, 1, 13.0f, 99.0f, 0x442d13, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-trunk-link:outline */
    {17, true, false, 0, 1, 69, 1, 12.0f, 99.0f, 0x442d13, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-motorway-link:outline */
    {17, true, false, 0, 1, 70, 1, 10.0f, 99.0f, 0x2f2e2c, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-tertiary:outline */
    {17, true, false, 0, 1, 71, 1, 9.0f, 99.0f, 0x442d13, 1.0f, 0.0f, {1.0f, 6, {{11.0f, 2.0f}, {14.0f, 5.0f}, {16.0f, 8.0f}, {18.0f, 30.0f}, {19.0f, 68.0f}, {20.0f, 138.0f}}}, {1.0f, 2, {{9.0f, 0.0f}, {10.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-secondary:outline */
    {17, true, false, 0, 1, 72, 1, 8.0f, 99.0f, 0x442d13, 1.0f, 0.0f, {1.0f, 8, {{8.0f, 0.0f}, {9.0f, 2.0f}, {10.0f, 4.0f}, {14.0f, 6.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 74.0f}, {20.0f, 144.0f}}}, {1.0f, 2, {{8.0f, 0.0f}, {9.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-primary:outline */
    {17, true, false, 0, 1, 73, 1, 6.0f, 99.0f, 0x442d13, 1.0f, 0.0f, {1.0f, 8, {{6.0f, 0.0f}, {7.0f, 2.0f}, {10.0f, 4.0f}, {14.0f, 6.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 74.0f}, {20.0f, 144.0f}}}, {1.0f, 2, {{6.0f, 0.0f}, {7.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-trunk:outline */
    {17, true, false, 0, 1, 74, 1, 5.0f, 99.0f, 0x442d13, 1.0f, 0.0f, {1.0f, 8, {{5.0f, 0.0f}, {6.0f, 2.0f}, {10.0f, 5.0f}, {14.0f, 5.0f}, {16.0f, 14.0f}, {18.0f, 38.0f}, {19.0f, 84.0f}, {20.0f, 168.0f}}}, {1.0f, 2, {{5.0f, 0.0f}, {6.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-motorway:outline */
    {17, true, false, 0, 0, 75, 1, 13.0f, 99.0f, 0x3d393d, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* tunnel-way-footway */
    {17, true, false, 0, 0, 76, 1, 13.0f, 99.0f, 0x3d393d, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {0.5f, 0.25f}},      /* tunnel-way-steps */
    {17, true, false, 0, 0, 77, 1, 13.0f, 99.0f, 0x3d393d, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* tunnel-way-path */
    {17, true, false, 0, 0, 78, 1, 13.0f, 99.0f, 0x383a3b, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* tunnel-way-cycleway */
    {17, true, false, 0, 1, 79, 1, 13.0f, 99.0f, 0x3f3f3e, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 16.0f}, {19.0f, 44.0f}, {20.0f, 88.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-track */
    {17, true, false, 0, 1, 80, 1, 13.0f, 99.0f, 0x2c272c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 20.0f}, {20.0f, 30.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-pedestrian */
    {17, true, false, 0, 1, 81, 1, 13.0f, 99.0f, 0x424241, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 2.0f}, {18.0f, 10.0f}, {19.0f, 28.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-service */
    {17, true, false, 0, 1, 82, 1, 13.0f, 99.0f, 0x3f3f3e, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-livingstreet */
    {17, true, false, 0, 1, 83, 1, 12.0f, 99.0f, 0x3f3f3e, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-minor */
    {17, true, false, 0, 1, 84, 1, 12.0f, 99.0f, 0x424241, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 2.0f}, {18.0f, 10.0f}, {19.0f, 28.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-bus */
    {17, true, false, 0, 1, 85, 1, 12.0f, 99.0f, 0x262829, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 20.0f}, {20.0f, 30.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-pedestrian-bicycle */
    {17, true, false, 0, 1, 86, 1, 12.0f, 99.0f, 0x262829, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-minor-bicycle */
    {17, true, false, 0, 1, 87, 1, 13.0f, 99.0f, 0x3f3f3e, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-tertiary-link */
    {17, true, false, 0, 1, 88, 1, 13.0f, 99.0f, 0x4c4528, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-arterial-link */
    {17, true, false, 0, 1, 89, 1, 13.0f, 99.0f, 0x4c4528, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-trunk-link */
    {17, true, false, 0, 1, 90, 1, 12.0f, 99.0f, 0x4c3919, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-motorway-link */
    {17, true, false, 0, 1, 91, 1, 10.0f, 99.0f, 0x3f3f3e, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-tertiary */
    {17, true, false, 0, 1, 92, 1, 9.0f, 99.0f, 0x4c4528, 1.0f, 0.0f, {1.0f, 6, {{11.0f, 1.0f}, {14.0f, 4.0f}, {16.0f, 6.0f}, {18.0f, 28.0f}, {19.0f, 64.0f}, {20.0f, 130.0f}}}, {1.0f, 2, {{9.0f, 0.0f}, {10.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-secondary */
    {17, true, false, 0, 1, 93, 1, 8.0f, 99.0f, 0x4c4528, 1.0f, 0.0f, {1.0f, 8, {{8.0f, 0.0f}, {9.0f, 1.0f}, {10.0f, 3.0f}, {14.0f, 5.0f}, {16.0f, 10.0f}, {18.0f, 34.0f}, {19.0f, 70.0f}, {20.0f, 140.0f}}}, {1.0f, 2, {{8.0f, 0.0f}, {9.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-primary */
    {17, true, false, 0, 1, 94, 1, 6.0f, 99.0f, 0x4c4528, 1.0f, 0.0f, {1.0f, 8, {{6.0f, 0.0f}, {7.0f, 1.0f}, {10.0f, 3.0f}, {14.0f, 5.0f}, {16.0f, 10.0f}, {18.0f, 34.0f}, {19.0f, 70.0f}, {20.0f, 140.0f}}}, {1.0f, 2, {{6.0f, 0.0f}, {7.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-trunk */
    {17, true, false, 0, 1, 95, 1, 5.0f, 99.0f, 0x4c3919, 1.0f, 0.0f, {1.0f, 8, {{5.0f, 0.0f}, {6.0f, 1.0f}, {10.0f, 4.0f}, {14.0f, 4.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 80.0f}, {20.0f, 160.0f}}}, {1.0f, 2, {{5.0f, 0.0f}, {6.0f, 1.0f}}}, 0, {0}},      /* tunnel-street-motorway */
    {17, true, false, 0, 0, 96, 1, 11.0f, 99.0f, 0x393c3f, 1.0f, 0.0f, {1.0f, 4, {{8.0f, 1.0f}, {13.0f, 1.0f}, {15.0f, 1.0f}, {20.0f, 14.0f}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 0.5f}}}, 0, {0}},      /* tunnel-transport-rail:outline */
    {17, true, false, 0, 0, 97, 1, 14.0f, 99.0f, 0x393c3f, 1.0f, 0.0f, {1.0f, 4, {{14.0f, 0.0f}, {15.0f, 1.0f}, {16.0f, 1.0f}, {20.0f, 14.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* tunnel-transport-rail-service:outline */
    {17, true, false, 0, 0, 98, 1, 11.0f, 99.0f, 0x383f43, 1.0f, 0.0f, {1.0f, 7, {{11.0f, 0.0f}, {12.0f, 1.0f}, {15.0f, 3.0f}, {16.0f, 3.0f}, {18.0f, 6.0f}, {19.0f, 8.0f}, {20.0f, 10.0f}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 0.5f}}}, 0, {0}},      /* tunnel-transport-subway:outline */
    {17, true, false, 0, 0, 99, 4, 14.0f, 99.0f, 0x393c3f, 1.0f, 0.0f, {1.0f, 4, {{15.0f, 0.0f}, {16.0f, 5.0f}, {18.0f, 7.0f}, {20.0f, 20.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 2, {0.1f, 0.5f}},      /* tunnel-transport-minorrail:outline */
    {17, true, false, 0, 0, 103, 1, 14.0f, 99.0f, 0x2d3031, 1.0f, 0.0f, {1.0f, 3, {{14.0f, 0.0f}, {15.0f, 1.0f}, {20.0f, 10.0f}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 0.5f}}}, 2, {2.0f, 2.0f}},      /* tunnel-transport-rail */
    {17, true, false, 0, 0, 104, 1, 14.0f, 99.0f, 0x2d3031, 1.0f, 0.0f, {1.0f, 3, {{15.0f, 0.0f}, {16.0f, 1.0f}, {20.0f, 10.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 2, {2.0f, 2.0f}},      /* tunnel-transport-rail-service */
    {17, true, false, 0, 0, 105, 1, 14.0f, 99.0f, 0x2d3134, 1.0f, 0.0f, {1.0f, 7, {{11.0f, 0.0f}, {12.0f, 1.0f}, {15.0f, 2.0f}, {16.0f, 2.0f}, {18.0f, 5.0f}, {19.0f, 6.0f}, {20.0f, 8.0f}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 0.5f}}}, 2, {2.0f, 2.0f}},      /* tunnel-transport-subway */
    {17, true, false, 0, 0, 106, 4, 13.0f, 99.0f, 0x393c3f, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {16.0f, 1.0f}, {17.0f, 2.0f}, {18.0f, 3.0f}, {20.0f, 5.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* tunnel-transport-minorrail */
    {19, false, false, 0, 0, 110, 1, 12.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 1, {{0.0f, 0.8f}}}, 0, {0}},      /* bridge */
    {16, false, false, 0, 0, 111, 1, 14.0f, 99.0f, 0x302732, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 0.25f}}}, 0, {0}},      /* street-pedestrian-zone */
    {17, true, false, 0, 1, 112, 1, 13.0f, 99.0f, 0x353432, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 2.0f}, {16.0f, 4.0f}, {18.0f, 18.0f}, {19.0f, 48.0f}, {20.0f, 96.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-track:outline */
    {17, true, false, 0, 1, 113, 1, 13.0f, 99.0f, 0x353432, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 2.0f}, {16.0f, 4.0f}, {18.0f, 14.0f}, {19.0f, 22.0f}, {20.0f, 33.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-pedestrian:outline */
    {17, true, false, 0, 1, 114, 1, 13.0f, 99.0f, 0x3e3d3c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 32.0f}, {20.0f, 48.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-service:outline */
    {17, true, false, 0, 1, 115, 1, 13.0f, 99.0f, 0x353432, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-livingstreet:outline */
    {17, true, false, 0, 1, 116, 1, 12.0f, 99.0f, 0x353432, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* street-minor:outline */
    {17, true, false, 0, 1, 117, 1, 12.0f, 99.0f, 0x3e3d3c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 32.0f}, {20.0f, 48.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* street-bus:outline */
    {17, true, false, 0, 1, 118, 1, 13.0f, 99.0f, 0x353432, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-tertiary-link:outline */
    {17, true, false, 0, 1, 119, 1, 13.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-arterial-link:outline */
    {17, true, false, 0, 1, 120, 1, 13.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-trunk-link:outline */
    {17, true, false, 0, 1, 121, 1, 12.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* street-motorway-link:outline */
    {17, true, false, 0, 1, 122, 1, 10.0f, 99.0f, 0x353432, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* street-tertiary:outline */
    {17, true, false, 0, 1, 123, 1, 9.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 6, {{11.0f, 2.0f}, {14.0f, 5.0f}, {16.0f, 8.0f}, {18.0f, 30.0f}, {19.0f, 68.0f}, {20.0f, 138.0f}}}, {1.0f, 2, {{9.0f, 0.0f}, {10.0f, 1.0f}}}, 0, {0}},      /* street-secondary:outline */
    {17, true, false, 0, 1, 124, 1, 8.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 8, {{8.0f, 0.0f}, {9.0f, 2.0f}, {10.0f, 4.0f}, {14.0f, 6.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 74.0f}, {20.0f, 144.0f}}}, {1.0f, 2, {{8.0f, 0.0f}, {9.0f, 1.0f}}}, 0, {0}},      /* street-primary:outline */
    {17, true, false, 0, 1, 125, 1, 6.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 8, {{6.0f, 0.0f}, {7.0f, 2.0f}, {10.0f, 4.0f}, {14.0f, 6.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 74.0f}, {20.0f, 144.0f}}}, {1.0f, 2, {{6.0f, 0.0f}, {7.0f, 1.0f}}}, 0, {0}},      /* street-trunk:outline */
    {17, true, false, 0, 1, 126, 1, 5.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 8, {{5.0f, 0.0f}, {6.0f, 2.0f}, {10.0f, 5.0f}, {14.0f, 5.0f}, {16.0f, 14.0f}, {18.0f, 38.0f}, {19.0f, 84.0f}, {20.0f, 168.0f}}}, {1.0f, 2, {{5.0f, 0.0f}, {6.0f, 1.0f}}}, 0, {0}},      /* street-motorway:outline */
    {17, true, false, 0, 0, 127, 1, 13.0f, 99.0f, 0x4f4751, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* way-footway */
    {17, true, false, 0, 0, 128, 1, 13.0f, 99.0f, 0x4f4751, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {0.5f, 0.25f}},      /* way-steps */
    {17, true, false, 0, 0, 129, 1, 13.0f, 99.0f, 0x4f4751, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* way-path */
    {17, true, false, 0, 0, 130, 1, 13.0f, 99.0f, 0x45494d, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* way-cycleway */
    {17, true, false, 0, 1, 131, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 16.0f}, {19.0f, 44.0f}, {20.0f, 88.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-track */
    {17, true, false, 0, 1, 132, 1, 13.0f, 99.0f, 0x302732, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 20.0f}, {20.0f, 30.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-pedestrian */
    {17, true, false, 0, 1, 133, 1, 13.0f, 99.0f, 0x575757, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 2.0f}, {18.0f, 10.0f}, {19.0f, 28.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-service */
    {17, true, false, 0, 1, 134, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-livingstreet */
    {17, true, false, 0, 1, 135, 1, 12.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* street-minor */
    {17, true, false, 0, 1, 136, 1, 12.0f, 99.0f, 0x575757, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 2.0f}, {18.0f, 10.0f}, {19.0f, 28.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* street-bus */
    {17, true, false, 0, 1, 137, 1, 12.0f, 99.0f, 0x24292d, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 20.0f}, {20.0f, 30.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* street-pedestrian-bicycle */
    {17, true, false, 0, 1, 138, 1, 12.0f, 99.0f, 0x24292d, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* street-minor-bicycle */
    {17, true, false, 0, 1, 139, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-tertiary-link */
    {17, true, false, 0, 1, 140, 1, 13.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-arterial-link */
    {17, true, false, 0, 1, 141, 1, 13.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* street-trunk-link */
    {17, true, false, 0, 1, 142, 1, 12.0f, 99.0f, 0x694710, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* street-motorway-link */
    {17, true, false, 0, 1, 143, 1, 10.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* street-tertiary */
    {17, true, false, 0, 1, 144, 1, 9.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 6, {{11.0f, 1.0f}, {14.0f, 4.0f}, {16.0f, 6.0f}, {18.0f, 28.0f}, {19.0f, 64.0f}, {20.0f, 130.0f}}}, {1.0f, 2, {{9.0f, 0.0f}, {10.0f, 1.0f}}}, 0, {0}},      /* street-secondary */
    {17, true, false, 0, 1, 145, 1, 8.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 8, {{8.0f, 0.0f}, {9.0f, 1.0f}, {10.0f, 3.0f}, {14.0f, 5.0f}, {16.0f, 10.0f}, {18.0f, 34.0f}, {19.0f, 70.0f}, {20.0f, 140.0f}}}, {1.0f, 2, {{8.0f, 0.0f}, {9.0f, 1.0f}}}, 0, {0}},      /* street-primary */
    {17, true, false, 0, 1, 146, 1, 6.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 8, {{6.0f, 0.0f}, {7.0f, 1.0f}, {10.0f, 3.0f}, {14.0f, 5.0f}, {16.0f, 10.0f}, {18.0f, 34.0f}, {19.0f, 70.0f}, {20.0f, 140.0f}}}, {1.0f, 2, {{6.0f, 0.0f}, {7.0f, 1.0f}}}, 0, {0}},      /* street-trunk */
    {17, true, false, 0, 1, 147, 1, 5.0f, 99.0f, 0x694710, 1.0f, 0.0f, {1.0f, 8, {{5.0f, 0.0f}, {6.0f, 1.0f}, {10.0f, 4.0f}, {14.0f, 4.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 80.0f}, {20.0f, 160.0f}}}, {1.0f, 2, {{5.0f, 0.0f}, {6.0f, 1.0f}}}, 0, {0}},      /* street-motorway */
    {17, true, false, 0, 0, 148, 1, 11.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 4, {{8.0f, 1.0f}, {13.0f, 1.0f}, {15.0f, 1.0f}, {20.0f, 14.0f}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* transport-rail:outline */
    {17, true, false, 0, 0, 149, 1, 14.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 4, {{14.0f, 0.0f}, {15.0f, 1.0f}, {16.0f, 1.0f}, {20.0f, 14.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* transport-rail-service:outline */
    {17, true, false, 0, 0, 150, 1, 11.0f, 99.0f, 0x45525c, 1.0f, 0.0f, {1.0f, 7, {{11.0f, 0.0f}, {12.0f, 1.0f}, {15.0f, 3.0f}, {16.0f, 3.0f}, {18.0f, 6.0f}, {19.0f, 8.0f}, {20.0f, 10.0f}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* transport-subway:outline */
    {17, true, false, 0, 0, 151, 4, 14.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 4, {{15.0f, 0.0f}, {16.0f, 5.0f}, {18.0f, 7.0f}, {20.0f, 20.0f}}}, {1.0f, 0, {{0}}}, 2, {0.1f, 0.5f}},      /* transport-minorrail:outline */
    {20, true, false, 0, 1, 155, 1, 13.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 2, {{11.0f, 1.0f}, {19.0f, 2.5f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* aerialway:outline */
    {17, true, false, 0, 0, 156, 1, 14.0f, 99.0f, 0x32373b, 1.0f, 0.0f, {1.0f, 3, {{14.0f, 0.0f}, {15.0f, 1.0f}, {20.0f, 10.0f}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 2, {2.0f, 2.0f}},      /* transport-rail */
    {17, true, false, 0, 0, 157, 1, 14.0f, 99.0f, 0x32373b, 1.0f, 0.0f, {1.0f, 3, {{15.0f, 0.0f}, {16.0f, 1.0f}, {20.0f, 10.0f}}}, {1.0f, 0, {{0}}}, 2, {2.0f, 2.0f}},      /* transport-rail-service */
    {17, true, false, 0, 0, 158, 1, 14.0f, 99.0f, 0x303940, 1.0f, 0.0f, {1.0f, 7, {{11.0f, 0.0f}, {12.0f, 1.0f}, {15.0f, 2.0f}, {16.0f, 2.0f}, {18.0f, 5.0f}, {19.0f, 6.0f}, {20.0f, 8.0f}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 2, {2.0f, 2.0f}},      /* transport-subway */
    {17, true, false, 0, 0, 159, 4, 13.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {16.0f, 1.0f}, {17.0f, 2.0f}, {18.0f, 3.0f}, {20.0f, 5.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* transport-minorrail */
    {20, true, false, 0, 1, 163, 1, 13.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 2, {{11.0f, 3.0f}, {19.0f, 5.5f}}}, {1.0f, 0, {{0}}}, 2, {2.0f, 3.0f}},      /* aerialway */
    {21, true, false, 0, 0, 164, 1, 10.0f, 99.0f, 0x4d6172, 1.0f, 0.0f, {1.0f, 1, {{0.0f, 1.1f}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 2, {2.0f, 2.0f}},      /* transport-ferry */
    {17, true, false, 0, 0, 165, 1, 14.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 4, {{15.0f, 0.0f}, {16.0f, 4.0f}, {18.0f, 8.0f}, {20.0f, 11.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-way-footway:bridge */
    {17, true, false, 0, 0, 166, 1, 14.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 4, {{15.0f, 0.0f}, {16.0f, 4.0f}, {18.0f, 8.0f}, {20.0f, 11.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-way-steps:bridge */
    {17, true, false, 0, 0, 167, 1, 14.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 4, {{15.0f, 0.0f}, {16.0f, 4.0f}, {18.0f, 8.0f}, {20.0f, 11.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-way-paths:bridge */
    {17, true, false, 0, 0, 168, 1, 14.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 25.0f}, {19.0f, 67.0f}, {20.0f, 134.0f}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 0, {0}},      /* bridge-street-track:bridge */
    {17, true, false, 0, 0, 169, 1, 12.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 3.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 19.0f}, {19.0f, 30.0f}, {20.0f, 45.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-pedestrian:bridge */
    {17, true, false, 0, 0, 170, 1, 14.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 25.0f}, {19.0f, 67.0f}, {20.0f, 134.0f}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 0, {0}},      /* bridge-street-service:bridge */
    {17, true, false, 0, 0, 171, 1, 12.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 3.0f}, {14.0f, 4.0f}, {16.0f, 8.0f}, {18.0f, 36.0f}, {19.0f, 90.0f}, {20.0f, 179.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-minor:bridge */
    {17, true, false, 0, 0, 172, 1, 12.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 3.0f}, {14.0f, 4.0f}, {16.0f, 8.0f}, {18.0f, 36.0f}, {19.0f, 90.0f}, {20.0f, 179.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-tertiary-link:bridge */
    {17, true, false, 0, 0, 173, 1, 13.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 3.0f}, {14.0f, 4.0f}, {16.0f, 10.0f}, {18.0f, 20.0f}, {20.0f, 56.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-street-arterial-link:bridge */
    {17, true, false, 0, 0, 174, 1, 13.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 3.0f}, {14.0f, 4.0f}, {16.0f, 10.0f}, {18.0f, 20.0f}, {20.0f, 56.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-street-trunk-link:bridge */
    {17, true, false, 0, 0, 175, 1, 12.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 3.0f}, {14.0f, 4.0f}, {16.0f, 10.0f}, {18.0f, 20.0f}, {20.0f, 56.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-street-motorway-link:bridge */
    {17, true, false, 0, 0, 176, 1, 12.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 3.0f}, {14.0f, 4.0f}, {16.0f, 8.0f}, {18.0f, 36.0f}, {19.0f, 90.0f}, {20.0f, 179.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-tertiary:bridge */
    {17, true, false, 0, 0, 177, 1, 11.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 6, {{11.0f, 3.0f}, {14.0f, 7.0f}, {16.0f, 11.0f}, {18.0f, 42.0f}, {19.0f, 95.0f}, {20.0f, 193.0f}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* bridge-street-secondary:bridge */
    {17, true, false, 0, 0, 178, 1, 8.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 8, {{8.0f, 0.0f}, {9.0f, 1.0f}, {10.0f, 6.0f}, {14.0f, 8.0f}, {16.0f, 17.0f}, {18.0f, 50.0f}, {19.0f, 104.0f}, {20.0f, 202.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-street-primary:bridge */
    {17, true, false, 0, 0, 179, 1, 7.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 8, {{7.0f, 0.0f}, {8.0f, 3.0f}, {10.0f, 6.0f}, {14.0f, 8.0f}, {16.0f, 17.0f}, {18.0f, 50.0f}, {19.0f, 104.0f}, {20.0f, 202.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-street-trunk:bridge */
    {17, true, false, 0, 0, 180, 1, 5.0f, 99.0f, 0x2c2b29, 1.0f, 0.0f, {1.0f, 8, {{5.0f, 0.0f}, {6.0f, 3.0f}, {10.0f, 7.0f}, {14.0f, 7.0f}, {16.0f, 20.0f}, {18.0f, 53.0f}, {19.0f, 118.0f}, {20.0f, 235.0f}}}, {1.0f, 1, {{0.0f, 0.5f}}}, 0, {0}},      /* bridge-street-motorway:bridge */
    {16, false, false, 0, 0, 181, 1, 12.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 0, {{0}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-pedestrian-zone */
    {17, true, false, 0, 0, 182, 1, 13.0f, 99.0f, 0x6c6c6c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 2.0f}, {16.0f, 4.0f}, {18.0f, 18.0f}, {19.0f, 48.0f}, {20.0f, 96.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-track:outline */
    {17, true, false, 0, 0, 183, 1, 13.0f, 99.0f, 0x6c6c6c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 2.0f}, {16.0f, 4.0f}, {18.0f, 14.0f}, {19.0f, 22.0f}, {20.0f, 33.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-pedestrian:outline */
    {17, true, false, 0, 0, 184, 1, 13.0f, 99.0f, 0x3e3d3c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 32.0f}, {20.0f, 48.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-service:outline */
    {17, true, false, 0, 0, 185, 1, 13.0f, 99.0f, 0x6c6c6c, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-livingstreet:outline */
    {17, true, false, 0, 0, 186, 1, 12.0f, 99.0f, 0x6c6c6c, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-minor:outline */
    {17, true, false, 0, 0, 187, 1, 12.0f, 99.0f, 0x3e3d3c, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 32.0f}, {20.0f, 48.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-bus:outline */
    {17, true, false, 0, 0, 188, 1, 13.0f, 99.0f, 0x6c6c6c, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-tertiary-link:outline */
    {17, true, false, 0, 0, 189, 1, 13.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-arterial-link:outline */
    {17, true, false, 0, 0, 190, 1, 13.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-trunk-link:outline */
    {17, true, false, 0, 0, 191, 1, 12.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 7.0f}, {18.0f, 14.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-motorway-link:outline */
    {17, true, false, 0, 0, 192, 1, 10.0f, 99.0f, 0x6c6c6c, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 2.0f}, {14.0f, 3.0f}, {16.0f, 6.0f}, {18.0f, 26.0f}, {19.0f, 64.0f}, {20.0f, 128.0f}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* bridge-street-tertiary:outline */
    {17, true, false, 0, 0, 193, 1, 9.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 6, {{11.0f, 2.0f}, {14.0f, 5.0f}, {16.0f, 8.0f}, {18.0f, 30.0f}, {19.0f, 68.0f}, {20.0f, 138.0f}}}, {1.0f, 2, {{9.0f, 0.0f}, {10.0f, 1.0f}}}, 0, {0}},      /* bridge-street-secondary:outline */
    {17, true, false, 0, 0, 194, 1, 8.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 8, {{8.0f, 0.0f}, {9.0f, 2.0f}, {10.0f, 4.0f}, {14.0f, 6.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 74.0f}, {20.0f, 144.0f}}}, {1.0f, 2, {{8.0f, 0.0f}, {9.0f, 1.0f}}}, 0, {0}},      /* bridge-street-primary:outline */
    {17, true, false, 0, 0, 195, 1, 6.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 8, {{6.0f, 0.0f}, {7.0f, 2.0f}, {10.0f, 4.0f}, {14.0f, 6.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 74.0f}, {20.0f, 144.0f}}}, {1.0f, 2, {{6.0f, 0.0f}, {7.0f, 1.0f}}}, 0, {0}},      /* bridge-street-trunk:outline */
    {17, true, false, 0, 0, 196, 1, 5.0f, 99.0f, 0x5a3104, 1.0f, 0.0f, {1.0f, 8, {{5.0f, 0.0f}, {6.0f, 2.0f}, {10.0f, 5.0f}, {14.0f, 5.0f}, {16.0f, 14.0f}, {18.0f, 38.0f}, {19.0f, 84.0f}, {20.0f, 168.0f}}}, {1.0f, 2, {{5.0f, 0.0f}, {6.0f, 1.0f}}}, 0, {0}},      /* bridge-street-motorway:outline */
    {17, true, false, 0, 0, 197, 1, 13.0f, 99.0f, 0x4f4751, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* bridge-way-footway */
    {17, true, false, 0, 0, 198, 1, 13.0f, 99.0f, 0x4f4751, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {0.5f, 0.25f}},      /* bridge-way-steps */
    {17, true, false, 0, 0, 199, 1, 13.0f, 99.0f, 0x4f4751, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* bridge-way-path */
    {17, true, false, 0, 0, 200, 1, 13.0f, 99.0f, 0x45494d, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {14.0f, 1.0f}, {15.0f, 1.0f}, {18.0f, 4.0f}, {20.0f, 6.0f}}}, {1.0f, 0, {{0}}}, 2, {1.5f, 0.75f}},      /* bridge-way-cycleway */
    {17, true, false, 0, 0, 201, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 16.0f}, {19.0f, 44.0f}, {20.0f, 88.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-track */
    {17, true, false, 0, 0, 202, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 20.0f}, {20.0f, 30.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-pedestrian */
    {17, true, false, 0, 0, 203, 1, 13.0f, 99.0f, 0x575757, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 2.0f}, {18.0f, 10.0f}, {19.0f, 28.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-service */
    {17, true, false, 0, 0, 204, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-livingstreet */
    {17, true, false, 0, 0, 205, 1, 12.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-minor */
    {17, true, false, 0, 0, 206, 1, 12.0f, 99.0f, 0x575757, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 2.0f}, {18.0f, 10.0f}, {19.0f, 28.0f}, {20.0f, 40.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-bus */
    {17, true, false, 0, 0, 207, 1, 12.0f, 99.0f, 0x24292d, 1.0f, 0.0f, {1.0f, 5, {{14.0f, 1.0f}, {16.0f, 3.0f}, {18.0f, 12.0f}, {19.0f, 20.0f}, {20.0f, 30.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-pedestrian-bicycle */
    {17, true, false, 0, 0, 208, 1, 12.0f, 99.0f, 0x24292d, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-minor-bicycle */
    {17, true, false, 0, 0, 209, 1, 13.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-tertiary-link */
    {17, true, false, 0, 0, 210, 1, 13.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-arterial-link */
    {17, true, false, 0, 0, 211, 1, 13.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{13.0f, 0.0f}, {14.0f, 1.0f}}}, 0, {0}},      /* bridge-street-trunk-link */
    {17, true, false, 0, 0, 212, 1, 12.0f, 99.0f, 0x694710, 1.0f, 0.0f, {1.0f, 5, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 12.0f}, {20.0f, 38.0f}}}, {1.0f, 2, {{12.0f, 0.0f}, {13.0f, 1.0f}}}, 0, {0}},      /* bridge-street-motorway-link */
    {17, true, false, 0, 0, 213, 1, 10.0f, 99.0f, 0x525252, 1.0f, 0.0f, {1.0f, 6, {{12.0f, 1.0f}, {14.0f, 2.0f}, {16.0f, 5.0f}, {18.0f, 24.0f}, {19.0f, 60.0f}, {20.0f, 120.0f}}}, {1.0f, 2, {{10.0f, 0.0f}, {11.0f, 1.0f}}}, 0, {0}},      /* bridge-street-tertiary */
    {17, true, false, 0, 0, 214, 1, 9.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 6, {{11.0f, 1.0f}, {14.0f, 4.0f}, {16.0f, 6.0f}, {18.0f, 28.0f}, {19.0f, 64.0f}, {20.0f, 130.0f}}}, {1.0f, 2, {{9.0f, 0.0f}, {10.0f, 1.0f}}}, 0, {0}},      /* bridge-street-secondary */
    {17, true, false, 0, 0, 215, 1, 8.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 8, {{8.0f, 0.0f}, {9.0f, 1.0f}, {10.0f, 3.0f}, {14.0f, 5.0f}, {16.0f, 10.0f}, {18.0f, 34.0f}, {19.0f, 70.0f}, {20.0f, 140.0f}}}, {1.0f, 2, {{8.0f, 0.0f}, {9.0f, 1.0f}}}, 0, {0}},      /* bridge-street-primary */
    {17, true, false, 0, 0, 216, 1, 6.0f, 99.0f, 0x695d2b, 1.0f, 0.0f, {1.0f, 8, {{6.0f, 0.0f}, {7.0f, 1.0f}, {10.0f, 3.0f}, {14.0f, 5.0f}, {16.0f, 10.0f}, {18.0f, 34.0f}, {19.0f, 70.0f}, {20.0f, 140.0f}}}, {1.0f, 2, {{6.0f, 0.0f}, {7.0f, 1.0f}}}, 0, {0}},      /* bridge-street-trunk */
    {17, true, false, 0, 0, 217, 1, 5.0f, 99.0f, 0x694710, 1.0f, 0.0f, {1.0f, 8, {{5.0f, 0.0f}, {6.0f, 1.0f}, {10.0f, 4.0f}, {14.0f, 4.0f}, {16.0f, 12.0f}, {18.0f, 36.0f}, {19.0f, 80.0f}, {20.0f, 160.0f}}}, {1.0f, 2, {{5.0f, 0.0f}, {6.0f, 1.0f}}}, 0, {0}},      /* bridge-street-motorway */
    {17, true, false, 0, 0, 218, 1, 11.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 4, {{8.0f, 1.0f}, {13.0f, 1.0f}, {15.0f, 1.0f}, {20.0f, 14.0f}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* bridge-transport-rail:outline */
    {17, true, false, 0, 0, 219, 1, 14.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 4, {{14.0f, 0.0f}, {15.0f, 1.0f}, {16.0f, 1.0f}, {20.0f, 14.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* bridge-transport-rail-service:outline */
    {17, true, false, 0, 0, 220, 1, 11.0f, 99.0f, 0x45525c, 1.0f, 0.0f, {1.0f, 7, {{11.0f, 0.0f}, {12.0f, 1.0f}, {15.0f, 3.0f}, {16.0f, 3.0f}, {18.0f, 6.0f}, {19.0f, 8.0f}, {20.0f, 10.0f}}}, {1.0f, 2, {{11.0f, 0.0f}, {12.0f, 1.0f}}}, 0, {0}},      /* bridge-transport-subway:outline */
    {17, true, false, 0, 0, 221, 4, 14.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 4, {{15.0f, 0.0f}, {16.0f, 5.0f}, {18.0f, 7.0f}, {20.0f, 20.0f}}}, {1.0f, 0, {{0}}}, 2, {0.1f, 0.5f}},      /* bridge-transport-minorrail:outline */
    {17, true, false, 0, 0, 225, 1, 14.0f, 99.0f, 0x32373b, 1.0f, 0.0f, {1.0f, 3, {{14.0f, 0.0f}, {15.0f, 1.0f}, {20.0f, 10.0f}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 2, {2.0f, 2.0f}},      /* bridge-transport-rail */
    {17, true, false, 0, 0, 226, 1, 14.0f, 99.0f, 0x32373b, 1.0f, 0.0f, {1.0f, 3, {{15.0f, 0.0f}, {16.0f, 1.0f}, {20.0f, 10.0f}}}, {1.0f, 0, {{0}}}, 2, {2.0f, 2.0f}},      /* bridge-transport-rail-service */
    {17, true, false, 0, 0, 227, 1, 14.0f, 99.0f, 0x303940, 1.0f, 0.0f, {1.0f, 7, {{11.0f, 0.0f}, {12.0f, 1.0f}, {15.0f, 2.0f}, {16.0f, 2.0f}, {18.0f, 5.0f}, {19.0f, 6.0f}, {20.0f, 8.0f}}}, {1.0f, 2, {{14.0f, 0.0f}, {15.0f, 1.0f}}}, 2, {2.0f, 2.0f}},      /* bridge-transport-subway */
    {17, true, false, 0, 0, 228, 4, 13.0f, 99.0f, 0x474e54, 1.0f, 0.0f, {1.0f, 5, {{13.0f, 0.0f}, {16.0f, 1.0f}, {17.0f, 2.0f}, {18.0f, 3.0f}, {20.0f, 5.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* bridge-transport-minorrail */
    {22, true, false, 0, 1, 232, 1, 0.0f, 99.0f, 0x282725, 1.0f, 0.0f, {1.0f, 3, {{0.0f, 0.0f}, {3.0f, 2.0f}, {10.0f, 8.0f}}}, {1.0f, 1, {{0.0f, 0.75f}}}, 0, {0}},      /* boundary-country:outline */
    {22, true, false, 0, 1, 233, 1, 0.0f, 99.0f, 0x282725, 1.0f, 0.0f, {1.0f, 3, {{0.0f, 0.0f}, {3.0f, 2.0f}, {10.0f, 8.0f}}}, {1.0f, 1, {{0.0f, 0.75f}}}, 0, {0}},      /* boundary-country-disputed:outline */
    {22, true, false, 0, 1, 234, 1, 7.0f, 99.0f, 0x282725, 1.0f, 0.0f, {1.0f, 3, {{7.0f, 0.0f}, {8.0f, 2.0f}, {10.0f, 4.0f}}}, {1.0f, 1, {{0.0f, 0.75f}}}, 0, {0}},      /* boundary-state:outline */
    {22, true, false, 0, 1, 235, 1, 0.0f, 99.0f, 0x575770, 1.0f, 0.0f, {1.0f, 3, {{0.0f, 0.0f}, {3.0f, 1.0f}, {10.0f, 4.0f}}}, {1.0f, 0, {{0}}}, 0, {0}},      /* boundary-country */
    {22, true, false, 0, 0, 236, 1, 0.0f, 99.0f, 0x4a4956, 1.0f, 0.0f, {1.0f, 3, {{0.0f, 0.0f}, {3.0f, 1.0f}, {10.0f, 4.0f}}}, {1.0f, 0, {{0}}}, 2, {2.0f, 1.0f}},      /* boundary-country-disputed */
    {22, true, false, 0, 0, 237, 1, 7.0f, 99.0f, 0x575770, 1.0f, 0.0f, {1.0f, 3, {{7.0f, 0.0f}, {8.0f, 1.0f}, {10.0f, 2.0f}}}, {1.0f, 2, {{7.0f, 0.0f}, {8.0f, 1.0f}}}, 4, {3.0f, 1.0f, 1.0f, 1.0f}},      /* boundary-state */
    {22, true, false, 0, 1, 238, 1, 4.0f, 99.0f, 0x132330, 1.0f, 0.0f, {1.0f, 3, {{0.0f, 0.0f}, {3.0f, 1.0f}, {10.0f, 4.0f}}}, {1.0f, 2, {{4.0f, 0.0f}, {5.0f, 1.0f}}}, 0, {0}},      /* boundary-country-maritime */
};
#endif
