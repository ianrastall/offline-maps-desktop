/* Puts a downloaded map in its place. The folder is laid out as Offline Maps does it, and either program may look after it:
     <region>/active.json                     which version is in use; replaced in one go
     <region>/versions/<version>/             package.mbtiles, search.sqlite and record.json
     <region>/staging/                        package.part and download.json of an unfinished download, and the lock
     <region>/extras, terrain, overlays/      the same again, with extras.sqlite, terrain.mbtiles or overlays.mbtiles
   A version is complete before active.json names it. So whenever the power fails, the old map is in use or the new one. */
#include "internal.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <bcrypt.h>
#include <winsqlite/winsqlite3.h>

enum { PATH_ROOM = 1024, MOST_ZOOM = 22 };
struct om_lock { HANDLE file; };
static const struct { const char *folder, *file; } kinds[OM_KINDS] = {{"", "package.mbtiles"}, {"/extras", "extras.sqlite"}, {"/terrain", "terrain.mbtiles"}, {"/overlays", "overlays.mbtiles"}};
void om_kind_folder(const char *folder, const char *id, om_kind kind, char *out, size_t size) { snprintf(out, size, "%s/%s%s", folder, id, kinds[kind].folder); }

static bool known(const char *folder, const char *id) { return folder && *folder && strlen(folder) < 600 && id && om_offer_find(id) >= 0; }
static wchar_t *wide_path(const char *path, wchar_t out[PATH_ROOM]) { return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, out, PATH_ROOM) ? out : NULL; }

om_status om_lock_region(const char *folder, const char *id, om_kind kind, om_lock **lock) {
    if (!lock) return OM_ERR_ARGUMENT;
    *lock = NULL;
    if (!known(folder, id) || (unsigned)kind >= OM_KINDS) return OM_ERR_ARGUMENT;
    char path[PATH_ROOM];
    wchar_t wide[PATH_ROOM];
    om_lock *l = malloc(sizeof *l);
    if (!l) return OM_ERR_MEMORY;
    snprintf(path, sizeof path, "%s/%s%s/staging/lock", folder, id, kinds[kind].folder);
    if (!wide_path(path, wide)) { free(l); return OM_ERR_ARGUMENT; }
    for (wchar_t *c = wide + 3; *c; ++c) if (*c == L'/' || *c == L'\\') { const wchar_t was = *c; *c = 0; CreateDirectoryW(wide, NULL); *c = was; }
    l->file = CreateFileW(wide, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    OVERLAPPED all = {0};
    if (l->file == INVALID_HANDLE_VALUE) { free(l); return OM_ERR_IO; }
    if (!LockFileEx(l->file, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, MAXDWORD, MAXDWORD, &all)) {
        const DWORD why = GetLastError();
        CloseHandle(l->file);
        free(l);
        return why == ERROR_LOCK_VIOLATION || why == ERROR_IO_PENDING ? OM_ERR_BUSY : OM_ERR_IO;
    }
    *lock = l;
    return OM_OK;
}
void om_unlock_region(om_lock *l) { if (l) { CloseHandle(l->file); free(l); } }

/* ---- Is it a map, and that of this region? ---- */
static om_status fingerprint(const char *file, char hex[65], uint64_t *size, om_progress tell, void *with, om_stop stop, void *stop_with) {
    enum { CHUNK = 1 << 20 };
    wchar_t wide[PATH_ROOM];
    const HANDLE h = wide_path(file, wide) ? CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL) : INVALID_HANDLE_VALUE;
    LARGE_INTEGER bytes = {0};
    BCRYPT_HASH_HANDLE hash = NULL;
    unsigned char *part = malloc(CHUNK), sum[32];
    om_status s = !part ? OM_ERR_MEMORY : h == INVALID_HANDLE_VALUE || !GetFileSizeEx(h, &bytes) || BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, NULL, 0, NULL, 0, 0) < 0 ? OM_ERR_IO : OM_OK;
    *size = 0;
    while (s == OM_OK) {
        DWORD n = 0;
        if (stop && stop(stop_with)) s = OM_STOPPED;
        else if (!ReadFile(h, part, CHUNK, &n, NULL)) s = OM_ERR_IO;
        else if (!n) break;
        else if (BCryptHashData(hash, part, n, 0) < 0) s = OM_ERR_IO;
        *size += n;
        if (tell && bytes.QuadPart) tell(with, OM_STEP_CHECK, *size / 2, (uint64_t)bytes.QuadPart);
    }
    if (s == OM_OK && (*size != (uint64_t)bytes.QuadPart || BCryptFinishHash(hash, sum, 32, 0) < 0)) s = OM_ERR_IO;
    if (s == OM_OK) for (int32_t i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", sum[i]);
    if (hash) BCryptDestroyHash(hash);
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    free(part);
    return s;
}

typedef struct text { char *s; size_t n, room; bool failed; } text;
static void put(text *t, const char *format, ...) {
    va_list a;
    va_start(a, format);
    const int k = vsnprintf(NULL, 0, format, a);
    va_end(a);
    if (k < 0 || t->failed) { t->failed = true; return; }
    if (t->n + (size_t)k + 1 > t->room) {
        char *more = realloc(t->s, t->room = (t->n + (size_t)k + 1) * 2);
        if (!more) { t->failed = true; return; }
        t->s = more;
    }
    va_start(a, format);
    vsnprintf(t->s + t->n, (size_t)k + 1, format, a);
    va_end(a);
    t->n += (size_t)k;
}
static void put_string(text *t, const char *s) {
    if (!s) { put(t, "null"); return; }
    put(t, "\"");
    for (; *s; ++s) {
        if (*s == '"' || *s == '\\') put(t, "\\%c", *s);
        else if ((unsigned char)*s < 32) put(t, "\\u%04x", *s);
        else put(t, "%c", *s);
    }
    put(t, "\"");
}
static void put_number(text *t, double v) {
    char s[40];
    for (int32_t digits = 1; digits <= 17; ++digits) { snprintf(s, sizeof s, "%.*g", digits, v); if (strtod(s, NULL) == v) break; }
    put(t, "%s%s", s, strpbrk(s, ".e") ? "" : ".0");
}
/* The names of the layers, from {"vector_layers": [{"id": "streets", "fields": {...}}, ...]}. Returns which of the layers it knows are there. */
enum { OF_MAP = 127, OF_LANDS = 7 << 7 };
static uint32_t put_layers(text *t, const char *json) {
    static const char *const ours[] = {"streets", "street_labels", "place_labels", "water_polygons", "land", "boundaries", "ocean", "flood_zones", "public_lands", "public_land_labels"};
    const char *p = json ? strstr(json, "\"vector_layers\"") : NULL;
    bool first = true;
    uint32_t any = 0;
    if (p) p = strchr(p, '[');
    for (int32_t depth = 0; p && *p; ++p) {
        if (*p == '[' || *p == '{') ++depth;
        else if (*p == ']' || *p == '}') { if (!--depth) break; }
        else if (*p == '"') {
            const char *begin = ++p;
            while (*p && *p != '"') p += *p == '\\' && p[1] ? 2 : 1;
            if (!*p) break;
            if (depth != 2 || p - begin != 2 || strncmp(begin, "id", 2)) continue;
            const char *v = p + 1 + strspn(p + 1, " \t\r\n");
            if (*v++ != ':') continue;
            v += strspn(v, " \t\r\n");
            const size_t n = *v == '"' ? strcspn(++v, "\"\\") : 0;
            if (!n || n > 99 || v[n] != '"') continue;
            char id[100];
            memcpy(id, v, n);
            id[n] = 0;
            for (int32_t i = 0; i < 10; ++i) if (!strcmp(id, ours[i])) any |= 1u << i;
            if (!first) put(t, ", ");
            first = false;
            put_string(t, id);
            p = v + n;
        }
    }
    return any;
}
typedef struct asked { om_stop stop; void *with; } asked;
static int give_up(void *with) { const asked *a = with; return a->stop && a->stop(a->with); }
static char *value(sqlite3 *db, const char *name) {
    sqlite3_stmt *q = NULL;
    char *out = NULL;
    if (sqlite3_prepare_v2(db, "SELECT value FROM metadata WHERE name = ?", -1, &q, NULL) == SQLITE_OK) {
        sqlite3_bind_text(q, 1, name, -1, SQLITE_STATIC);
        const char *v = sqlite3_step(q) == SQLITE_ROW ? (const char *)sqlite3_column_text(q, 0) : NULL;
        if (v) { v += strspn(v, " \t\r\n"); size_t n = strlen(v); while (n && strchr(" \t\r\n", v[n - 1])) --n; if ((out = malloc(n + 1)) != NULL) { memcpy(out, v, n); out[n] = 0; } }
    }
    sqlite3_finalize(q);
    return out;
}
static int32_t zoom_of(const char *s) { char *end = NULL; const long v = s && *s >= '0' && *s <= '9' ? strtol(s, &end, 10) : -1; return v >= 0 && v <= MOST_ZOOM && end && !*end ? (int32_t)v : -1; }

/* Looks through all of the file, and writes what the record says of it. */
static om_status examine(const char *file, int32_t offer, bool lands, text *t, double at[4], om_stop stop, void *stop_with) {
    asked a = {stop, stop_with};
    sqlite3 *db = om_database(file);
    sqlite3_stmt *q = NULL;
    if (!db) return OM_ERR_FORMAT;
    sqlite3_progress_handler(db, 20000, give_up, &a);
    char *format = value(db, "format"), *least = value(db, "minzoom"), *most = value(db, "maxzoom"), *bounds = value(db, "bounds"), *json = value(db, "json");
    const char *names[] = {"name", "version", "author", "license", "attribution"};
    char *said[5];
    for (int32_t i = 0; i < 5; ++i) said[i] = value(db, names[i]);
    const int32_t low = zoom_of(least), high = zoom_of(most);
    char rest;
    bool ok = format && !strcmp(format, "pbf") && low >= 0 && high >= low && said[0] && bounds && sscanf(bounds, "%lf , %lf , %lf , %lf %c", at, at + 1, at + 2, at + 3, &rest) == 4;
    for (int32_t i = 0; i < 4; ++i) ok = ok && isfinite(at[i]);
    ok = ok && (lands ? om_offer_holds(offer, at) : om_offer_fits(offer, at));
    if (ok) {
        put(t, "  \"metadata\": {\n    \"name\": "); put_string(t, said[0]);
        put(t, ",\n    \"version\": "); put_string(t, said[1]);
        put(t, ",\n    \"format\": \"pbf\",\n    \"min_zoom\": %d,\n    \"max_zoom\": %d,\n    \"bounds\": {\n      \"west\": ", low, high); put_number(t, at[0]);
        put(t, ",\n      \"south\": "); put_number(t, at[1]);
        put(t, ",\n      \"east\": "); put_number(t, at[2]);
        put(t, ",\n      \"north\": "); put_number(t, at[3]);
        put(t, "\n    },\n    \"author\": "); put_string(t, said[2]);
        put(t, ",\n    \"license\": "); put_string(t, said[3]);
        put(t, ",\n    \"attribution\": "); put_string(t, said[4]);
        put(t, ",\n    \"vector_layers\": [");
        const uint32_t layers = put_layers(t, json);
        ok = lands ? (layers & OF_LANDS) == OF_LANDS : (layers & OF_MAP) != 0;
        put(t, "]\n  },\n");
    }
    ok = ok && sqlite3_prepare_v2(db, "PRAGMA quick_check", -1, &q, NULL) == SQLITE_OK && sqlite3_step(q) == SQLITE_ROW && !strcmp((const char *)sqlite3_column_text(q, 0), "ok");
    sqlite3_finalize(q);
    q = NULL;
    /* Tiles from some zoom up to the last without a gap. A small region may begin above the least. */
    long long tiles = 0, bytes = 0;
    int32_t before = -1;
    ok = ok && sqlite3_prepare_v2(db, "SELECT zoom_level, COUNT(*), SUM(LENGTH(tile_data)) FROM tiles GROUP BY zoom_level ORDER BY zoom_level", -1, &q, NULL) == SQLITE_OK;
    put(t, "  \"check\": {\n    \"tiles_per_zoom\": {");
    for (int got = SQLITE_ROW; ok;) {
        got = sqlite3_step(q);
        if (got != SQLITE_ROW) { ok = got == SQLITE_DONE; break; }
        const long long z = sqlite3_column_int64(q, 0), n = sqlite3_column_int64(q, 1);
        ok = z >= low && z <= high && (before < 0 || z == before + 1);
        put(t, "%s\n      \"%lld\": %lld", before < 0 ? "" : ",", z, n);
        before = (int32_t)z;
        tiles += n;
        bytes += sqlite3_column_int64(q, 2);
    }
    ok = ok && before == high;
    put(t, "\n    },\n    \"total_tiles\": %lld,\n    \"tile_bytes\": %lld\n  }\n}\n", tiles, bytes);
    sqlite3_finalize(q);
    sqlite3_close(db);
    free(format); free(least); free(most); free(bounds); free(json);
    for (int32_t i = 0; i < 5; ++i) free(said[i]);
    return give_up(&a) ? OM_STOPPED : t->failed ? OM_ERR_MEMORY : ok ? OM_OK : OM_ERR_FORMAT;
}

/* ---- Into its place ---- */
static void clear(const char *base) {
    static const char *const names[] = {"package.part", "download.json", "search.sqlite", "terrain.part.mbtiles", "staging.json"};
    char path[PATH_ROOM];
    for (int32_t i = 0; i < 5; ++i) { snprintf(path, sizeof path, "%s/staging/%s", base, names[i]); om_remove_file(path); }
}
/* The end of all work: `part`, and `beside` for a map, become the version in use. `mark`: 12 digits or more. */
static om_status place(const char *base, om_kind kind, const char *part, const char *beside, const char *now, const char *mark, const text *record) {
    char version[40], to[PATH_ROOM], active[100];
    size_t n = 0;
    if (record->failed) return OM_ERR_MEMORY;
    for (const char *c = now; *c; ++c) if (*c != '-' && *c != ':') version[n++] = *c;
    snprintf(version + n, sizeof version - n, "-%.12s", mark);
    snprintf(to, sizeof to, "%s/versions/%s/record.json", base, version);
    if (!om_write_file(to, record->s, record->n)) return OM_ERR_IO;
    snprintf(to, sizeof to, "%s/versions/%s/search.sqlite", base, version);
    if (beside && !om_move_file(beside, to)) return OM_ERR_IO;
    snprintf(to, sizeof to, "%s/versions/%s/%s", base, version, kinds[kind].file);
    if (!om_move_file(part, to)) return OM_ERR_IO;
    const int k = snprintf(active, sizeof active, "{\"schema\":1,\"version\":\"%s\"}", version);
    snprintf(to, sizeof to, "%s/active.json", base);
    return om_write_file(to, active, (size_t)k) ? OM_OK : OM_ERR_IO;
}
static void put_source(text *t, const char *id, const om_origin *from) {
    put(t, "{\n  \"schema\": 1,\n  \"region_id\": \"%s\",\n  \"source\": {\n    \"url\": ", id); put_string(t, from->url);
    put(t, ",\n    \"etag\": "); put_string(t, from->etag);
    put(t, ",\n    \"last_modified\": "); put_string(t, from->last_modified);
    put(t, "\n  },\n");
}
static void put_bounds(text *t, const double at[4], const char *before) {
    static const char *const names[] = {"west", "south", "east", "north"};
    put(t, "%s\"bounds\": {", before);
    for (int32_t i = 0; i < 4; ++i) { put(t, "%s\n%s  \"%s\": ", i ? "," : "", before, names[i]); put_number(t, at[i]); }
    put(t, "\n%s},\n", before);
}
om_status om_install_map(const char *folder, const char *id, const om_origin *from, const char *scratch, om_progress tell, void *with, om_stop stop, void *stop_with) {
    if (!known(folder, id) || !from || !from->url) return OM_ERR_ARGUMENT;
    char base[PATH_ROOM - 100], part[PATH_ROOM], index[PATH_ROOM], quick[PATH_ROOM], hex[65] = "", now[24];
    uint64_t size;
    double at[4] = {0};
    text what = {0}, record = {0};
    om_kind_folder(folder, id, OM_KIND_MAP, base, sizeof base);
    snprintf(part, sizeof part, "%s/staging/package.part", base);
    snprintf(index, sizeof index, "%s/staging/search.sqlite", base);
    om_status s = fingerprint(part, hex, &size, tell, with, stop, stop_with);
    if (s == OM_OK) s = examine(part, om_offer_find(id), false, &what, at, stop, stop_with);
    if (s == OM_OK) {
        /* The database is written all over while it is made, which takes an hour on a USB disk and a minute on another. */
        const bool aside = scratch && *scratch && strlen(scratch) < 600;
        snprintf(quick, sizeof quick, "%s/offline-maps-%lu-%s.sqlite", aside ? scratch : "", GetCurrentProcessId(), id);
        s = om_make_index(part, hex, aside ? quick : index, tell, with, stop, stop_with);
        if (aside && s == OM_OK) {
            wchar_t a[PATH_ROOM], b[PATH_ROOM];
            if (!wide_path(quick, a) || !wide_path(index, b) || !CopyFileExW(a, b, NULL, NULL, NULL, 0)) s = OM_ERR_IO;
        }
        if (aside) om_remove_file(quick);
    }
    if (s == OM_OK && stop && stop(stop_with)) s = OM_STOPPED;
    if (s == OM_OK) {
        om_now(now);
        put_source(&record, id, from);
        put(&record, "  \"downloaded_at\": "); put_string(&record, from->downloaded_at ? from->downloaded_at : now);
        put(&record, ",\n  \"verified_at\": \"%s\",\n  \"byte_length\": %llu,\n  \"sha256\": \"%s\",\n", now, size, hex);
        put(&record, "  \"attribution\": \"\xc2\xa9 OpenStreetMap contributors\",\n  \"license_url\": \"https://www.openstreetmap.org/copyright\",\n%s", what.s);
        s = place(base, OM_KIND_MAP, part, index, now, hex, &record);
    }
    if (s == OM_OK || s == OM_ERR_FORMAT) clear(base); else om_remove_file(index);
    free(what.s);
    free(record.s);
    return s;
}

om_status om_install_lands(const char *folder, const char *id, const om_origin *from, om_progress tell, void *with, om_stop stop, void *stop_with) {
    if (!known(folder, id) || !from || !from->url) return OM_ERR_ARGUMENT;
    char base[PATH_ROOM - 100], part[PATH_ROOM], hex[65] = "", now[24];
    uint64_t size;
    double at[4] = {0};
    text what = {0}, record = {0};
    om_kind_folder(folder, id, OM_KIND_LANDS, base, sizeof base);
    snprintf(part, sizeof part, "%s/staging/package.part", base);
    om_status s = fingerprint(part, hex, &size, tell, with, stop, stop_with);
    if (s == OM_OK) s = examine(part, om_offer_find(id), true, &what, at, stop, stop_with);
    if (s == OM_OK) {
        static const char *const names[] = {"flood_product", "flood_effective", "public_lands", "built_at"};
        om_now(now);
        put_source(&record, id, from);
        put(&record, "  \"byte_length\": %llu,\n  \"sha256\": \"%s\",\n  \"downloaded_at\": ", size, hex); put_string(&record, from->downloaded_at ? from->downloaded_at : now);
        put(&record, ",\n");
        put_bounds(&record, at, "  ");
        put(&record, "  \"sources\": {");
        sqlite3 *db = om_database(part);
        for (int32_t i = 0; i < 4; ++i) {
            char key[60];
            snprintf(key, sizeof key, "offline-us-maps:%s", names[i]);
            char *v = db ? value(db, key) : NULL;
            put(&record, "%s\n    \"%s\": ", i ? "," : "", names[i]);
            put_string(&record, v ? v : "");
            free(v);
        }
        sqlite3_close(db);
        put(&record, "\n  },\n  \"attribution\": \"Flood zones: FEMA National Flood Hazard Layer. Public lands: USGS PAD-US. Both public domain.\"\n}\n");
        s = place(base, OM_KIND_LANDS, part, NULL, now, hex, &record);
    }
    if (s == OM_OK || s == OM_ERR_FORMAT) clear(base);
    free(what.s);
    free(record.s);
    return s;
}

/* ---- Addresses, fuel and outdoor places ---- */
static bool one_text(sqlite3 *db, const char *sql, char *out, size_t size) {
    sqlite3_stmt *q = NULL;
    const char *v = sqlite3_prepare_v2(db, sql, -1, &q, NULL) == SQLITE_OK && sqlite3_step(q) == SQLITE_ROW ? (const char *)sqlite3_column_text(q, 0) : NULL;
    const bool ok = v && strlen(v) < size;
    if (ok) strcpy(out, v);
    sqlite3_finalize(q);
    return ok;
}
bool om_places_record(const char *file, char *out, size_t size) {
    char schema[20];
    sqlite3 *db = file && out && size ? om_database(file) : NULL;
    const bool ok = db && one_text(db, "SELECT value FROM meta WHERE key = 'extras_schema'", schema, sizeof schema) && !strcmp(schema, "2") && one_text(db, "SELECT value FROM meta WHERE key = 'record'", out, size);
    sqlite3_close(db);
    return ok;
}
om_status om_install_places(const char *folder, const char *id, const char *sha256, const char *record, om_progress tell, void *with, om_stop stop, void *stop_with) {
    if (!known(folder, id) || !sha256 || !record) return OM_ERR_ARGUMENT;
    char base[PATH_ROOM - 100], part[PATH_ROOM], hex[65] = "", now[24], said[40];
    uint64_t size;
    asked a = {stop, stop_with};
    om_kind_folder(folder, id, OM_KIND_PLACES, base, sizeof base);
    snprintf(part, sizeof part, "%s/staging/package.part", base);
    om_status s = fingerprint(part, hex, &size, tell, with, stop, stop_with);
    if (s == OM_OK && strcmp(hex, sha256)) s = OM_ERR_FORMAT;
    if (s == OM_OK) {
        sqlite3 *db = om_database(part);
        if (db) sqlite3_progress_handler(db, 20000, give_up, &a);
        /* Only where nobody lives there are no towns. */
        const bool ok = db && one_text(db, "PRAGMA quick_check(1)", said, sizeof said) && !strcmp(said, "ok") && one_text(db, "SELECT COUNT(*) FROM entries", said, sizeof said) &&
            one_text(db, "SELECT EXISTS (SELECT 1 FROM towns) OR NOT (EXISTS (SELECT 1 FROM stations) OR EXISTS (SELECT 1 FROM addresses))", said, sizeof said) && !strcmp(said, "1");
        sqlite3_close(db);
        s = give_up(&a) ? OM_STOPPED : ok ? OM_OK : OM_ERR_FORMAT;
    }
    if (s == OM_OK) {
        const text all = {(char *)record, strlen(record), 0, false};
        om_now(now);
        s = place(base, OM_KIND_PLACES, part, NULL, now, hex, &all);
    }
    if (s == OM_OK || s == OM_ERR_FORMAT) clear(base);
    return s;
}

/* ---- Heights, out of an archive of the whole world ----
   PMTiles, version 3: a header of 127 bytes, a directory of tiles by their number along a Hilbert curve, more such directories that this
   one names, and the pictures. */
enum { HEADER = 127, NEAR_BY = 512 << 10, AT_ONCE = 16 << 20, DEEPEST = 12, LEVELS = 4 };
static const uint64_t MOST_HEIGHTS = (uint64_t)40 << 30;
typedef struct spot { uint64_t id, from; uint32_t length; int32_t x, y; int32_t z; bool here; } spot;
typedef struct entry { uint64_t id, from; uint32_t length, run; } entry;
typedef struct directory { uint64_t from; entry *all; size_t count; } directory;
typedef struct heights { const om_archive *a; uint64_t root, root_size, leaves, leaves_size, data, data_size; int32_t packing, low, high; directory open[LEVELS]; } heights;

static void squares(const double at[4], int32_t z, int32_t out[4]) {
    const om_point a = om_from_degrees(at[0], at[3]), b = om_from_degrees(at[2], at[1]);
    const double n = (double)((int64_t)1 << z), v[4] = {a.x * n, a.y * n, b.x * n, b.y * n};
    for (int32_t i = 0; i < 4; ++i) out[i] = v[i] < 0 ? 0 : v[i] >= n ? (int32_t)n - 1 : (int32_t)v[i];
}
bool om_same_ground(const double a[4], const double b[4]) {
    int32_t x[4], y[4];
    squares(a, DEEPEST, x);
    squares(b, DEEPEST, y);
    return !memcmp(x, y, sizeof x);
}
static uint64_t along_curve(int32_t z, uint32_t x, uint32_t y) {
    uint64_t d = (((uint64_t)1 << (2 * z)) - 1) / 3;
    for (uint32_t s = z ? 1u << (z - 1) : 0; s; s >>= 1) {
        const uint32_t rx = (x & s) != 0, ry = (y & s) != 0;
        d += (uint64_t)s * s * ((3 * rx) ^ ry);
        if (!ry) {
            if (rx) { x = s - 1 - x; y = s - 1 - y; }
            const uint32_t t = x;
            x = y;
            y = t;
        }
    }
    return d;
}
static uint64_t eight(const unsigned char *p) { uint64_t v; memcpy(&v, p, 8); return v; }
static bool varint(const unsigned char **p, const unsigned char *end, uint64_t *v) {
    *v = 0;
    for (int32_t shift = 0; shift < 64 && *p < end; shift += 7) { const unsigned char c = *(*p)++; *v |= (uint64_t)(c & 127) << shift; if (c < 128) return true; }
    return false;
}
static om_status read_directory(const heights *h, uint64_t from, uint64_t size, directory *out) {
    if (!size || size > AT_ONCE) return OM_ERR_FORMAT;
    unsigned char *raw = malloc((size_t)size), *open = NULL;
    size_t n = (size_t)size;
    om_status s = raw ? h->a->fetch(h->a->with, from, (uint32_t)size, raw) : OM_ERR_MEMORY;
    if (s == OM_OK && h->packing == 2) { s = om_gunzip(raw, n, (size_t)256 << 20, &open, &n); free(raw); raw = open; }
    if (s == OM_OK) {
        const unsigned char *p = raw, *end = raw + n;
        uint64_t count, v, id = 0;
        entry *all = varint(&p, end, &count) && count <= n ? calloc((size_t)count + 1, sizeof *all) : NULL;
        bool ok = all != NULL;
        for (size_t i = 0; ok && i < count; ++i) { ok = varint(&p, end, &v) && v <= UINT64_MAX - id; all[i].id = id += v; }
        for (size_t i = 0; ok && i < count; ++i) { ok = varint(&p, end, &v) && v <= UINT32_MAX; all[i].run = (uint32_t)v; }
        for (size_t i = 0; ok && i < count; ++i) { ok = varint(&p, end, &v) && v <= AT_ONCE; all[i].length = (uint32_t)v; }
        for (size_t i = 0; ok && i < count; ++i) { ok = varint(&p, end, &v) && (v || i); all[i].from = v ? v - 1 : i ? all[i - 1].from + all[i - 1].length : 0; }
        if (ok) { free(out->all); *out = (directory){from, all, (size_t)count}; } else { free(all); s = OM_ERR_FORMAT; }
    }
    free(raw);
    return s;
}
/* The tiles are asked for in the order of their numbers, so only the directories on the way to the last one are kept. */
static om_status find_tile(heights *h, spot *w) {
    for (int32_t level = 0; level < LEVELS; ++level) {
        const directory *d = &h->open[level];
        size_t low = 0, high = d->count;
        while (low < high) { const size_t at = (low + high) / 2; if (d->all[at].id <= w->id) low = at + 1; else high = at; }
        if (!low) return OM_OK;
        const entry e = d->all[low - 1];
        if (e.run) {
            if (w->id - e.id >= e.run) return OM_OK;
            if (!e.length || e.from > h->data_size || e.length > h->data_size - e.from) return OM_ERR_FORMAT;
            w->from = h->data + e.from;
            w->length = e.length;
            return OM_OK;
        }
        if (level + 1 == LEVELS || e.from > h->leaves_size || e.length > h->leaves_size - e.from) return OM_ERR_FORMAT;
        if (h->open[level + 1].all && h->open[level + 1].from == h->leaves + e.from) continue;
        const om_status s = read_directory(h, h->leaves + e.from, e.length, &h->open[level + 1]);
        if (s != OM_OK) return s;
    }
    return OM_ERR_FORMAT;
}
static int by_number(const void *a, const void *b) { const spot *x = a, *y = b; return (x->id > y->id) - (x->id < y->id); }
static int by_place(const void *a, const void *b) {
    const spot *x = a, *y = b;
    return x->from != y->from ? (x->from > y->from) - (x->from < y->from) : x->length != y->length ? (x->length > y->length) - (x->length < y->length) : by_number(a, b);
}
static om_status find_tiles(heights *h, const double area[4], spot **out, size_t *count, asked *a) {
    unsigned char head[HEADER];
    om_status s = h->a->fetch(h->a->with, 0, HEADER, head);
    if (s != OM_OK) return s;
    h->root = eight(head + 8); h->root_size = eight(head + 16); h->leaves = eight(head + 40); h->leaves_size = eight(head + 48); h->data = eight(head + 56); h->data_size = eight(head + 64);
    h->packing = head[97]; h->low = head[100]; h->high = head[101] < DEEPEST ? head[101] : DEEPEST;
    const uint64_t all = h->a->length;
    /* Pictures in WebP, not packed again */
    if (memcmp(head, "PMTiles", 7) || head[7] != 3 || (h->packing != 1 && h->packing != 2) || head[98] != 1 || head[99] != 4 || h->low > h->high ||
        h->root > all || h->root_size > all - h->root || h->leaves > all || h->leaves_size > all - h->leaves || h->data > all || h->data_size > all - h->data) return OM_ERR_FORMAT;
    if ((s = read_directory(h, h->root, h->root_size, &h->open[0])) != OM_OK) return s;
    size_t n = 0, k = 0;
    int32_t q[4];
    for (int32_t z = h->low; z <= h->high; ++z) { squares(area, z, q); n += (size_t)(q[2] - q[0] + 1) * (size_t)(q[3] - q[1] + 1); }
    spot *w = calloc(n, sizeof *w);
    if (!w) return OM_ERR_MEMORY;
    for (int32_t z = h->low; z <= h->high; ++z) { squares(area, z, q); for (int32_t x = q[0]; x <= q[2]; ++x) for (int32_t y = q[1]; y <= q[3]; ++y) w[k++] = (spot){.id = along_curve(z, (uint32_t)x, (uint32_t)y), .z = z, .x = x, .y = y}; }
    qsort(w, n, sizeof *w, by_number);
    k = 0;
    for (size_t i = 0; s == OM_OK && i < n; ++i) { if (i % 1024 == 0 && give_up(a)) s = OM_STOPPED; else if ((s = find_tile(h, &w[i])) == OM_OK && w[i].length) w[k++] = w[i]; }
    if (s == OM_OK && !k) s = OM_ERR_FORMAT;
    if (s != OM_OK) { free(w); return s; }
    qsort(w, k, sizeof *w, by_place);
    *out = w;
    *count = k;
    return OM_OK;
}
static bool run_sql(sqlite3 *db, const char *sql) { return sqlite3_exec(db, sql, NULL, NULL, NULL) == SQLITE_OK; }
/* The database of an unfinished download, or a new one; and marks what it has already. */
static sqlite3 *open_heights(const char *file, bool fresh, spot *w, size_t n) {
    sqlite3 *db = NULL;
    sqlite3_stmt *q = NULL;
    if (fresh) om_remove_file(file);
    bool ok = sqlite3_open_v2(file, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_NOMUTEX, NULL) == SQLITE_OK && run_sql(db, "PRAGMA journal_mode = DELETE; PRAGMA synchronous = NORMAL;"
        "CREATE TABLE IF NOT EXISTS metadata (name TEXT PRIMARY KEY, value TEXT);"
        "CREATE TABLE IF NOT EXISTS tiles (zoom_level INTEGER, tile_column INTEGER, tile_row INTEGER, tile_data BLOB, PRIMARY KEY (zoom_level, tile_column, tile_row));") &&
        sqlite3_prepare_v2(db, "SELECT 1 FROM tiles WHERE zoom_level = ? AND tile_column = ? AND tile_row = ?", -1, &q, NULL) == SQLITE_OK;
    for (size_t i = 0; ok && i < n; ++i) {
        w[i].here = false;
        if (fresh) continue;
        sqlite3_bind_int(q, 1, w[i].z);
        sqlite3_bind_int(q, 2, w[i].x);
        sqlite3_bind_int(q, 3, (1 << w[i].z) - 1 - w[i].y);
        const int got = sqlite3_step(q);
        w[i].here = got == SQLITE_ROW;
        ok = got == SQLITE_ROW || got == SQLITE_DONE;
        sqlite3_reset(q);
    }
    sqlite3_finalize(q);
    if (!ok) { sqlite3_close(db); db = NULL; }
    return db;
}
/* Making sure that something is on a hard disk takes up to a second, longer than fetching it. So this is done every few seconds,
   and at the end or when it is stopped. A power failure costs what came since. */
#define SAVE_EVERY 5000
static om_status load_heights(sqlite3 *db, const om_archive *from, const spot *w, size_t n, om_progress tell, void *with, asked *a) {
    unsigned char *data = malloc(AT_ONCE);
    sqlite3_stmt *q = NULL;
    uint64_t all = 0, done = 0, saved = 0;
    bool unsaved = false;
    om_status s = !data ? OM_ERR_MEMORY : sqlite3_prepare_v2(db, "INSERT OR REPLACE INTO tiles (zoom_level, tile_column, tile_row, tile_data) VALUES (?, ?, ?, ?)", -1, &q, NULL) == SQLITE_OK ? OM_OK : OM_ERR_IO;
#define AGAIN(i) ((i) && w[i].from == w[(i) - 1].from && w[i].length == w[(i) - 1].length)       /* several squares share one picture, of the sea for instance */
    for (size_t i = 0; i < n; ++i) { if (!AGAIN(i)) all += w[i].length; if (!AGAIN(i) && w[i].here) done += w[i].length; }
    for (size_t i = 0; s == OM_OK && i < n;) {
        if (w[i].here) { ++i; continue; }
        /* What lies close together is fetched at once. */
        const uint64_t begin = w[i].from;
        uint64_t end = begin + w[i].length;
        size_t last = i;
        for (size_t k = i + 1; k < n && w[k].from <= end + NEAR_BY && w[k].from + w[k].length - begin <= AT_ONCE; ++k) if (!w[k].here) { if (w[k].from + w[k].length > end) end = w[k].from + w[k].length; last = k; }
        if (tell) tell(with, OM_STEP_LOAD, done, all);
        if (give_up(a)) { s = OM_STOPPED; break; }
        s = from->fetch(from->with, begin, (uint32_t)(end - begin), data);
        if (s != OM_OK) break;
        for (size_t k = i; k <= last; ++k) {
            const unsigned char *p = data + (w[k].from - begin);
            if (!w[k].here && (w[k].length < 12 || memcmp(p, "RIFF", 4) || memcmp(p + 8, "WEBP", 4))) s = OM_ERR_FORMAT;
        }
        if (s != OM_OK) break;
        if (!unsaved) {
            if (!run_sql(db, "BEGIN")) { s = OM_ERR_IO; break; }
            unsaved = true;
            saved = GetTickCount64();
        }
        for (size_t k = i; s == OM_OK && k <= last; ++k) {
            const unsigned char *p = data + (w[k].from - begin);
            if (w[k].here) continue;
            sqlite3_bind_int(q, 1, w[k].z);
            sqlite3_bind_int(q, 2, w[k].x);
            sqlite3_bind_int(q, 3, (1 << w[k].z) - 1 - w[k].y);
            sqlite3_bind_blob(q, 4, p, (int)w[k].length, SQLITE_STATIC);
            if (sqlite3_step(q) != SQLITE_DONE) s = OM_ERR_IO;
            sqlite3_reset(q);
            if (!AGAIN(k)) done += w[k].length;
        }
        if (s == OM_OK && GetTickCount64() - saved >= SAVE_EVERY) {
            unsaved = false;
            if (!run_sql(db, "COMMIT")) s = OM_ERR_IO;
        }
        i = last + 1;
    }
    /* Also what came before the connection broke or somebody stopped it. If it is the disk that fails, SQLite takes back what is not whole. */
    if (!sqlite3_get_autocommit(db) && !run_sql(db, "COMMIT") && s == OM_OK) s = OM_ERR_IO;
#undef AGAIN
    if (s == OM_OK && tell) tell(with, OM_STEP_LOAD, all, all);
    sqlite3_finalize(q);
    free(data);
    return s;
}
om_status om_install_terrain(const char *folder, const char *id, const om_archive *archive, const double area[4], uint64_t spare, uint64_t *needed,
                             om_progress tell, void *with, om_stop stop, void *stop_with) {
    if (!known(folder, id) || !archive || !archive->fetch || !archive->from.url || !area || !needed) return OM_ERR_ARGUMENT;
    const char *mark = archive->from.etag ? archive->from.etag : archive->from.last_modified;
    if (!mark) return OM_ERR_ARGUMENT;
    char base[PATH_ROOM - 100], part[PATH_ROOM], state[PATH_ROOM], hex[65] = "", now[24], credit[16384];
    asked a = {stop, stop_with};
    heights h = {.a = archive};
    spot *w = NULL;
    size_t n = 0, had = 0;
    text same = {0}, record = {0};
    sqlite3 *db = NULL;
    om_kind_folder(folder, id, OM_KIND_TERRAIN, base, sizeof base);
    snprintf(part, sizeof part, "%s/staging/terrain.part.mbtiles", base);
    snprintf(state, sizeof state, "%s/staging/staging.json", base);
    om_status s = find_tiles(&h, area, &w, &n, &a);
    for (int32_t i = 0; i < LEVELS; ++i) free(h.open[i].all);
    if (s != OM_OK) { free(w); return s; }

    uint64_t kept = 0, missing = 0;
    for (size_t i = 0; i < n; ++i) if (!i || w[i].from != w[i - 1].from || w[i].length != w[i - 1].length) kept += w[i].length;
    /* Written as Offline Maps writes it, so that either goes on with what the other began */
    static const char *const names[] = {"west", "south", "east", "north"};
    put(&same, "{\"url\":"); put_string(&same, archive->from.url);
    put(&same, ",\"validator\":"); put_string(&same, mark);
    put(&same, ",\"bounds\":{");
    for (int32_t i = 0; i < 4; ++i) { put(&same, "%s\"%s\":", i ? "," : "", names[i]); put_number(&same, area[i]); }
    put(&same, "},\"max_zoom\":%d}", h.high);
    if (same.failed) s = OM_ERR_MEMORY;
    else if (kept > MOST_HEIGHTS) s = OM_ERR_FORMAT;
    char *before = s == OM_OK ? (char *)om_read_file(state, 1 << 16, &had) : NULL;
    if (s == OM_OK && before && !strcmp(before, same.s)) db = open_heights(part, false, w, n);
    if (s == OM_OK && !db) {
        if (!om_write_file(state, same.s, same.n) || (db = open_heights(part, true, w, n)) == NULL) s = OM_ERR_IO;
    }
    free(before);
    if (s == OM_OK) {
        wchar_t wide[PATH_ROOM];
        ULARGE_INTEGER room = {0};
        for (size_t i = 0; i < n; ++i) if (!w[i].here) missing += w[i].length;
        *needed = missing + spare;
        snprintf(state, sizeof state, "%s/staging", base);
        if (!wide_path(state, wide) || !GetDiskFreeSpaceExW(wide, &room, NULL, NULL)) s = OM_ERR_IO;
        else if (room.QuadPart < *needed) s = OM_ERR_SPACE;
    }
    if (s == OM_OK) s = load_heights(db, archive, w, n, tell, with, &a);
    if (s == OM_OK) {
        if (tell) tell(with, OM_STEP_CHECK, 0, 0);
        char count[40];
        if (!one_text(db, "SELECT COUNT(*) FROM tiles", count, sizeof count)) s = OM_ERR_IO;
        else if (strtoull(count, NULL, 10) != n) s = OM_ERR_FORMAT;
    }
    if (s == OM_OK) {
        om_terrain_credit(id, credit, sizeof credit);
        text bounds = {0};
        for (int32_t i = 0; i < 4; ++i) { put(&bounds, i ? "," : ""); put_number(&bounds, area[i]); }
        char title[200], least[8], most[8];
        snprintf(title, sizeof title, "%s terrain", om_offer_at(om_offer_find(id)).name);
        snprintf(least, sizeof least, "%d", h.low);
        snprintf(most, sizeof most, "%d", h.high);
        const char *const said[][2] = {{"name", title}, {"format", "webp"}, {"encoding", "terrarium"}, {"minzoom", least}, {"maxzoom", most}, {"bounds", bounds.s}, {"attribution", credit}};
        sqlite3_stmt *q = NULL;
        bool ok = !bounds.failed && run_sql(db, "BEGIN") && sqlite3_prepare_v2(db, "INSERT OR REPLACE INTO metadata (name, value) VALUES (?, ?)", -1, &q, NULL) == SQLITE_OK;
        for (int32_t i = 0; ok && i < 7; ++i) {
            sqlite3_bind_text(q, 1, said[i][0], -1, SQLITE_STATIC);
            sqlite3_bind_text(q, 2, said[i][1], -1, SQLITE_STATIC);
            ok = sqlite3_step(q) == SQLITE_DONE;
            sqlite3_reset(q);
        }
        sqlite3_finalize(q);
        if (!ok || !run_sql(db, "COMMIT")) s = OM_ERR_IO;
        free(bounds.s);
    }
    if (db && sqlite3_close(db) != SQLITE_OK && s == OM_OK) s = OM_ERR_IO;
    if (s == OM_OK) {
        BCRYPT_HASH_HANDLE hash = NULL;
        unsigned char sum[32] = {0};
        if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, NULL, 0, NULL, 0, 0) < 0 || BCryptHashData(hash, (PUCHAR)same.s, (ULONG)same.n, 0) < 0 || BCryptFinishHash(hash, sum, 32, 0) < 0) s = OM_ERR_IO;
        if (hash) BCryptDestroyHash(hash);
        for (int32_t i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", sum[i]);
        om_now(now);
        put_source(&record, id, &archive->from);
        put(&record, "  \"archive_length\": %llu,\n", archive->length);
        put_bounds(&record, area, "  ");
        put(&record, "  \"min_zoom\": %d,\n  \"max_zoom\": %d,\n  \"tiles\": %llu,\n  \"bytes\": %llu,\n  \"downloaded_at\": \"%s\",\n  \"attribution\": ", h.low, h.high, (unsigned long long)n, kept, now);
        put_string(&record, credit);
        put(&record, "\n}\n");
        if (s == OM_OK) s = place(base, OM_KIND_TERRAIN, part, NULL, now, hex, &record);
    }
    if (s == OM_OK || s == OM_ERR_FORMAT) clear(base);
    free(w);
    free(same.s);
    free(record.s);
    return s;
}

/* 20261231T235959Z-0123456789ab, as either program names a version; and "-old" for one that is being removed */
static bool is_version(const char *s) {
    static const char like[] = "00000000T000000Z-xxxxxxxxxxxx";
    size_t i = 0;
    for (; like[i]; ++i) {
        const char c = s[i];
        if (like[i] == '0' ? c < '0' || c > '9' : like[i] == 'x' ? !((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')) : c != like[i]) return false;
    }
    return !s[i] || !strcmp(s + i, "-old");
}
int32_t om_tidy_region(const char *folder, const char *id, om_kind kind) {
    if (!known(folder, id) || (unsigned)kind >= OM_KINDS) return 0;
    char path[PATH_ROOM], old[PATH_ROOM + 8];
    wchar_t a[PATH_ROOM], b[PATH_ROOM + 8];
    size_t size;
    char base[PATH_ROOM - 200];
    om_kind_folder(folder, id, kind, base, sizeof base);
    om_lock *lock;
    if (om_lock_region(folder, id, kind, &lock) != OM_OK) return 1;
    snprintf(path, sizeof path, "%s/active.json", base);
    char *active = (char *)om_read_file(path, 1 << 16, &size), *v = active ? strstr(active, "\"version\"") : NULL, now[64] = "";
    if (v && (v = strchr(v + 9, '"')) != NULL && strcspn(v + 1, "\"") < sizeof now) snprintf(now, sizeof now, "%.*s", (int)strcspn(v + 1, "\""), v + 1);
    free(active);
    snprintf(path, sizeof path, "%s/versions/%s/%s", base, now, kinds[kind].file);
    int32_t left = 0, n = 0;
    /* Only beside a map that is there */
    if (is_version(now) && wide_path(path, a) && GetFileAttributesW(a) != INVALID_FILE_ATTRIBUTES) {
        snprintf(path, sizeof path, "%s/versions", base);
        om_id *all = om_list_folders(path, &n);
        for (int32_t i = 0; all && i < n; ++i) {
            if (!is_version(all[i].text) || !strcmp(all[i].text, now)) continue;
            snprintf(path, sizeof path, "%s/versions/%s", base, all[i].text);
            snprintf(old, sizeof old, "%s%s", path, strstr(all[i].text, "-old") ? "" : "-old");
            /* Windows does not rename a folder with an open file in it: so it is all or nothing. */
            if (!wide_path(path, a) || !MultiByteToWideChar(CP_UTF8, 0, old, -1, b, PATH_ROOM + 8) || (strcmp(path, old) && !MoveFileExW(a, b, 0))) { ++left; continue; }
            static const char *const files[] = {"search.sqlite", "record.json"};
            for (int32_t k = 0; k < 3; ++k) { char file[PATH_ROOM + 40]; snprintf(file, sizeof file, "%s/%s", old, k < 2 ? files[k] : kinds[kind].file); om_remove_file(file); }
            if (!RemoveDirectoryW(b)) ++left;
        }
        free(all);
    }
    om_unlock_region(lock);
    return left;
}
