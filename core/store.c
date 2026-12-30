/* Puts a downloaded map in its place. The folder is laid out as Offline Maps does it, and either program may look after it:
     <region>/active.json                     which version is in use; replaced in one go
     <region>/versions/<version>/             package.mbtiles, search.sqlite and record.json
     <region>/staging/                        package.part and download.json of an unfinished download, and the lock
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

static bool known(const char *folder, const char *id) { return folder && *folder && strlen(folder) < 600 && id && om_offer_find(id) >= 0; }
static wchar_t *wide_path(const char *path, wchar_t out[PATH_ROOM]) { return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, out, PATH_ROOM) ? out : NULL; }

om_status om_lock_region(const char *folder, const char *id, om_lock **lock) {
    if (!lock) return OM_ERR_ARGUMENT;
    *lock = NULL;
    if (!known(folder, id)) return OM_ERR_ARGUMENT;
    char path[PATH_ROOM];
    wchar_t wide[PATH_ROOM];
    om_lock *l = malloc(sizeof *l);
    if (!l) return OM_ERR_MEMORY;
    snprintf(path, sizeof path, "%s/%s/staging/lock", folder, id);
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
/* The names of the layers, from {"vector_layers": [{"id": "streets", "fields": {...}}, ...]}. Returns whether one is of Shortbread. */
static bool put_layers(text *t, const char *json) {
    static const char *const ours[] = {"streets", "street_labels", "place_labels", "water_polygons", "land", "boundaries", "ocean"};
    const char *p = json ? strstr(json, "\"vector_layers\"") : NULL;
    bool any = false, first = true;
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
            for (int32_t i = 0; i < 7; ++i) any |= !strcmp(id, ours[i]);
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
static om_status examine(const char *file, int32_t offer, text *t, om_stop stop, void *stop_with) {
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
    double at[4] = {0};
    char rest;
    bool ok = format && !strcmp(format, "pbf") && low >= 0 && high >= low && said[0] && bounds && sscanf(bounds, "%lf , %lf , %lf , %lf %c", at, at + 1, at + 2, at + 3, &rest) == 4;
    for (int32_t i = 0; i < 4; ++i) ok = ok && isfinite(at[i]);
    ok = ok && at[0] < at[2] && at[1] < at[3] && om_offer_fits(offer, at);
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
        ok = put_layers(t, json);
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
static void clear(const char *folder, const char *id) {
    static const char *const names[] = {"package.part", "download.json", "search.sqlite"};
    char path[PATH_ROOM];
    for (int32_t i = 0; i < 3; ++i) { snprintf(path, sizeof path, "%s/%s/staging/%s", folder, id, names[i]); om_remove_file(path); }
}
om_status om_install_map(const char *folder, const char *id, const om_origin *from, const char *scratch, om_progress tell, void *with, om_stop stop, void *stop_with) {
    if (!known(folder, id) || !from || !from->url) return OM_ERR_ARGUMENT;
    char part[PATH_ROOM], index[PATH_ROOM], quick[PATH_ROOM], to[PATH_ROOM], hex[65] = "", now[24], version[40];
    uint64_t size;
    text what = {0}, record = {0};
    snprintf(part, sizeof part, "%s/%s/staging/package.part", folder, id);
    snprintf(index, sizeof index, "%s/%s/staging/search.sqlite", folder, id);
    om_status s = fingerprint(part, hex, &size, tell, with, stop, stop_with);
    if (s == OM_OK) s = examine(part, om_offer_find(id), &what, stop, stop_with);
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
    if (s == OM_OK) {
        om_now(now);
        size_t n = 0;
        for (const char *c = now; *c; ++c) if (*c != '-' && *c != ':') version[n++] = *c;
        snprintf(version + n, sizeof version - n, "-%.12s", hex);
        put(&record, "{\n  \"schema\": 1,\n  \"region_id\": \"%s\",\n  \"source\": {\n    \"url\": ", id); put_string(&record, from->url);
        put(&record, ",\n    \"etag\": "); put_string(&record, from->etag);
        put(&record, ",\n    \"last_modified\": "); put_string(&record, from->last_modified);
        put(&record, "\n  },\n  \"downloaded_at\": "); put_string(&record, from->downloaded_at ? from->downloaded_at : now);
        put(&record, ",\n  \"verified_at\": \"%s\",\n  \"byte_length\": %llu,\n  \"sha256\": \"%s\",\n", now, size, hex);
        put(&record, "  \"attribution\": \"\xc2\xa9 OpenStreetMap contributors\",\n  \"license_url\": \"https://www.openstreetmap.org/copyright\",\n%s", what.s);
        if (record.failed) s = OM_ERR_MEMORY;
    }
    if (s == OM_OK && stop && stop(stop_with)) s = OM_STOPPED;
    if (s == OM_OK) {
        s = OM_ERR_IO;
        snprintf(to, sizeof to, "%s/%s/versions/%s/record.json", folder, id, version);
        const bool noted = om_write_file(to, record.s, record.n);
        snprintf(to, sizeof to, "%s/%s/versions/%s/search.sqlite", folder, id, version);
        const bool found = noted && om_move_file(index, to);
        snprintf(to, sizeof to, "%s/%s/versions/%s/package.mbtiles", folder, id, version);
        if (found && om_move_file(part, to)) {
            char active[100];
            const int n = snprintf(active, sizeof active, "{\"schema\":1,\"version\":\"%s\"}", version);
            snprintf(to, sizeof to, "%s/%s/active.json", folder, id);
            if (om_write_file(to, active, (size_t)n)) s = OM_OK;
        }
    }
    if (s == OM_OK || s == OM_ERR_FORMAT) clear(folder, id); else om_remove_file(index);
    free(what.s);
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
int32_t om_tidy_region(const char *folder, const char *id) {
    if (!known(folder, id)) return 0;
    char path[PATH_ROOM], old[PATH_ROOM + 8];
    wchar_t a[PATH_ROOM], b[PATH_ROOM + 8];
    size_t size;
    om_lock *lock;
    if (om_lock_region(folder, id, &lock) != OM_OK) return 1;
    snprintf(path, sizeof path, "%s/%s/active.json", folder, id);
    char *active = (char *)om_read_file(path, 1 << 16, &size), *v = active ? strstr(active, "\"version\"") : NULL, now[64] = "";
    if (v && (v = strchr(v + 9, '"')) != NULL && strcspn(v + 1, "\"") < sizeof now) snprintf(now, sizeof now, "%.*s", (int)strcspn(v + 1, "\""), v + 1);
    free(active);
    snprintf(path, sizeof path, "%s/%s/versions/%s/package.mbtiles", folder, id, now);
    int32_t left = 0, n = 0;
    /* Only beside a map that is there */
    if (is_version(now) && wide_path(path, a) && GetFileAttributesW(a) != INVALID_FILE_ATTRIBUTES) {
        snprintf(path, sizeof path, "%s/%s/versions", folder, id);
        om_id *all = om_list_folders(path, &n);
        for (int32_t i = 0; all && i < n; ++i) {
            if (!is_version(all[i].text) || !strcmp(all[i].text, now)) continue;
            snprintf(path, sizeof path, "%s/%s/versions/%s", folder, id, all[i].text);
            snprintf(old, sizeof old, "%s%s", path, strstr(all[i].text, "-old") ? "" : "-old");
            /* Windows does not rename a folder with an open file in it: so it is all or nothing. */
            if (!wide_path(path, a) || !MultiByteToWideChar(CP_UTF8, 0, old, -1, b, PATH_ROOM + 8) || (strcmp(path, old) && !MoveFileExW(a, b, 0))) { ++left; continue; }
            static const char *const files[] = {"package.mbtiles", "search.sqlite", "record.json"};
            for (int32_t k = 0; k < 3; ++k) { char file[PATH_ROOM + 40]; snprintf(file, sizeof file, "%s/%s", old, files[k]); om_remove_file(file); }
            if (!RemoveDirectoryW(b)) ++left;
        }
        free(all);
    }
    om_unlock_region(lock);
    return left;
}
