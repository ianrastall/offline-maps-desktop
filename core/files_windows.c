/* What the core needs of the operating system: files with UTF-8 names, and the SQLite that is part of Windows. */
#include "internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <winsqlite/winsqlite3.h>

static wchar_t *widen(const char *s) {
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0);
    wchar_t *w = n > 0 ? malloc((size_t)n * sizeof *w) : NULL;
    if (w) MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}

unsigned char *om_read_file(const char *path, size_t limit, size_t *size) {
    wchar_t *wide = widen(path);
    if (!wide) return NULL;
    unsigned char *data = NULL;
    const HANDLE h = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    free(wide);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER bytes;
    if (GetFileSizeEx(h, &bytes) && bytes.QuadPart >= 0 && (size_t)bytes.QuadPart <= limit && limit < 1u << 31 && (data = malloc((size_t)bytes.QuadPart + 1)) != NULL) {
        DWORD got = 0;
        if (ReadFile(h, data, (DWORD)bytes.QuadPart, &got, NULL) && got == (DWORD)bytes.QuadPart) { data[got] = 0; *size = got; }
        else { free(data); data = NULL; }
    }
    CloseHandle(h);
    return data;
}

static int by_text(const void *a, const void *b) { return strcmp(((const om_id *)a)->text, ((const om_id *)b)->text); }
om_id *om_list_folders(const char *folder, int32_t *count) {
    *count = 0;
    size_t room = 64;
    om_id *all = malloc(room * sizeof *all);
    char *pattern = malloc(strlen(folder) + 3);
    if (!all || !pattern) { free(all); free(pattern); return NULL; }
    sprintf(pattern, "%s/*", folder);
    wchar_t *wide = widen(pattern);
    free(pattern);
    WIN32_FIND_DATAW f = {0};
    const HANDLE h = wide ? FindFirstFileExW(wide, FindExInfoBasic, &f, FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH) : INVALID_HANDLE_VALUE;
    free(wide);
    if (h == INVALID_HANDLE_VALUE) return all;
    do {
        om_id id = {{0}};
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || f.cFileName[0] == '.') continue;
        if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, f.cFileName, -1, id.text, sizeof id.text, NULL, NULL)) continue;
        if ((size_t)*count == room) {
            om_id *more = realloc(all, (room *= 2) * sizeof *all);
            if (!more) { free(all); FindClose(h); *count = 0; return NULL; }
            all = more;
        }
        all[(*count)++] = id;
    } while (FindNextFileW(h, &f));
    FindClose(h);
    qsort(all, (size_t)*count, sizeof *all, by_text);
    return all;
}

/* "immutable" keeps SQLite from locking or repairing anything. */
struct sqlite3 *om_database(const char *file) {
    char *address = malloc(strlen(file) * 3 + 40);
    if (!address) return NULL;
    char *to = address + sprintf(address, file[0] && file[1] == ':' ? "file:///" : "file:");
    for (const char *c = file; *c; ++c) {
        if (*c == '\\') *to++ = '/';
        else if ((*c >= '0' && *c <= '9') || (*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || strchr("/:-_.", *c)) *to++ = *c;
        else to += sprintf(to, "%%%02X", (unsigned char)*c);
    }
    strcpy(to, "?immutable=1");
    sqlite3 *db = NULL;
    const bool ok = sqlite3_open_v2(address, &db, SQLITE_OPEN_READONLY | SQLITE_OPEN_URI | SQLITE_OPEN_NOMUTEX, NULL) == SQLITE_OK &&
        sqlite3_exec(db, "PRAGMA cache_size=-1024", NULL, NULL, NULL) == SQLITE_OK;
    free(address);
    /* A map may come from anywhere: what its file defines runs no functions that do more than calculate. */
    if (ok) {
        sqlite3_db_config(db, SQLITE_DBCONFIG_DEFENSIVE, 1, (int *)NULL);
        sqlite3_db_config(db, SQLITE_DBCONFIG_TRUSTED_SCHEMA, 0, (int *)NULL);
        sqlite3_limit(db, SQLITE_LIMIT_LENGTH, 256 << 20);
        return db;
    }
    sqlite3_close(db);
    return NULL;
}
struct om_package { sqlite3 *db; sqlite3_stmt *find; };

om_package *om_package_open(const char *file, bool places) {
    om_package *p = calloc(1, sizeof *p);
    if (p && (p->db = om_database(file)) != NULL &&
        sqlite3_prepare_v2(p->db, places ? "SELECT category, name, lon, lat FROM entries WHERE kind='poi' AND lat>=? AND lat<=? AND lon>=? AND lon<=?"
                                         : "SELECT tile_data FROM tiles WHERE zoom_level=? AND tile_column=? AND tile_row=? LIMIT 1", -1, &p->find, NULL) == SQLITE_OK) return p;
    om_package_close(p);
    return NULL;
}
void om_package_close(om_package *p) {
    if (!p) return;
    sqlite3_finalize(p->find);
    sqlite3_close(p->db);
    free(p);
}
om_status om_package_tile(om_package *p, int32_t zoom, int32_t x, int32_t y, const unsigned char **data, size_t *size) {
    *data = NULL;
    *size = 0;
    sqlite3_reset(p->find);
    sqlite3_bind_int(p->find, 1, zoom);
    sqlite3_bind_int(p->find, 2, x);
    sqlite3_bind_int(p->find, 3, (1 << zoom) - 1 - y);
    const int got = sqlite3_step(p->find);
    if (got == SQLITE_DONE) return OM_OK;
    if (got != SQLITE_ROW) return OM_ERR_IO;
    const void *blob = sqlite3_column_blob(p->find, 0);
    const int n = sqlite3_column_bytes(p->find, 0);
    if (n > 16 << 20) return OM_ERR_FORMAT;
    if (blob && n >= 2) { *data = blob; *size = (size_t)n; }
    return OM_OK;
}
om_status om_package_places(om_package *p, double west, double south, double east, double north, om_place_found found, void *with) {
    sqlite3_reset(p->find);
    const double at[4] = {south, north, west, east};
    for (int i = 0; i < 4; ++i) sqlite3_bind_double(p->find, i + 1, at[i]);
    int got;
    while ((got = sqlite3_step(p->find)) == SQLITE_ROW) {
        const char *category = (const char *)sqlite3_column_text(p->find, 0), *name = (const char *)sqlite3_column_text(p->find, 1);
        if (category && !found(with, category, name ? name : "", sqlite3_column_double(p->find, 2), sqlite3_column_double(p->find, 3))) return OM_ERR_MEMORY;
    }
    return got == SQLITE_DONE ? OM_OK : OM_ERR_IO;
}

const unsigned char *om_map_file(const char *file, size_t *size) {
    *size = 0;
    wchar_t *wide = widen(file);
    const HANDLE h = wide ? CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL) : INVALID_HANDLE_VALUE;
    free(wide);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER bytes = {0};
    const HANDLE m = GetFileSizeEx(h, &bytes) && bytes.QuadPart > 0 ? CreateFileMappingW(h, NULL, PAGE_READONLY, 0, 0, NULL) : NULL;
    const unsigned char *data = m ? MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0) : NULL;
    if (m) CloseHandle(m);
    CloseHandle(h);
    if (data) *size = (size_t)bytes.QuadPart;
    return data;
}
void om_unmap_file(const unsigned char *data) { if (data) UnmapViewOfFile(data); }
/* Virus scanners and the like open new files for a moment. Whether it is worth trying again, after waiting a little: for half a second in all */
static bool try_again(int32_t tries) {
    const DWORD why = GetLastError();
    if (tries >= 10 || (why != ERROR_SHARING_VIOLATION && why != ERROR_ACCESS_DENIED)) return false;
    Sleep(50);
    return true;
}
bool om_write_file(const char *file, const void *data, size_t size) {
    wchar_t *wide = widen(file), *part = wide ? malloc((wcslen(wide) + 8) * sizeof *part) : NULL;
    bool ok = false;
    if (part && size < 1u << 31) {
        for (wchar_t *c = wcscpy(part, wide) + 3; *part && *(c - 1) && *c; ++c) if (*c == L'/' || *c == L'\\') { const wchar_t was = *c; *c = 0; CreateDirectoryW(part, NULL); *c = was; }
        wcscat(part, L".part");
        const HANDLE h = CreateFileW(part, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD done = 0;
            ok = WriteFile(h, data, (DWORD)size, &done, NULL) && done == size && FlushFileBuffers(h);
            CloseHandle(h);
            if (ok) for (int32_t i = 0; !(ok = MoveFileExW(part, wide, MOVEFILE_REPLACE_EXISTING)) && try_again(i); ++i) {}
            if (!ok) DeleteFileW(part);
        }
    }
    free(part);
    free(wide);
    return ok;
}
void om_remove_file(const char *file) {
    wchar_t *wide = widen(file);
    if (wide) for (int32_t i = 0; !DeleteFileW(wide) && try_again(i); ++i) {}
    free(wide);
}
bool om_move_file(const char *from, const char *to) {
    wchar_t *a = widen(from), *b = widen(to);
    if (b) for (wchar_t *c = b + 3; *b && *(c - 1) && *c; ++c) if (*c == L'/' || *c == L'\\') { const wchar_t was = *c; *c = 0; CreateDirectoryW(b, NULL); *c = was; }
    bool ok = false;
    if (a && b) for (int32_t i = 0; !(ok = MoveFileExW(a, b, MOVEFILE_WRITE_THROUGH)) && try_again(i); ++i) {}
    free(a);
    free(b);
    return ok;
}
void om_now(char out[24]) {
    SYSTEMTIME t;
    GetSystemTime(&t);
    snprintf(out, 24, "%04u-%02u-%02uT%02u:%02u:%02uZ", t.wYear % 10000u, t.wMonth % 100u, t.wDay % 100u, t.wHour % 100u, t.wMinute % 100u, t.wSecond % 100u);
}
void om_remove_files(const char *folder, const char *prefix) {
    char pattern[1100], file[1400];
    if (!*prefix || snprintf(pattern, sizeof pattern, "%s/%s*", folder, prefix) >= (int)sizeof pattern) return;
    wchar_t *wide = widen(pattern);
    WIN32_FIND_DATAW f = {0};
    const HANDLE h = wide ? FindFirstFileW(wide, &f) : INVALID_HANDLE_VALUE;
    free(wide);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char name[800];
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || !WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, name, sizeof name, NULL, NULL)) continue;
        if (snprintf(file, sizeof file, "%s/%s", folder, name) >= (int)sizeof file) continue;
        wide = widen(file);
        if (wide) DeleteFileW(wide);
        free(wide);
    } while (FindNextFileW(h, &f));
    FindClose(h);
}
