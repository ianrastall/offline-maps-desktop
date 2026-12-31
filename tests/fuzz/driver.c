/* Feeds a target with changed copies of its samples and keeps those that reach new code.
   Usage: <program> <folder of samples> <seconds> [seed] [file to write the present input to]
   An input that crashes the target is in that file. Build it with -fsanitize-coverage=trace-pc (see run.sh). */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int fuzz_one(const uint8_t *data, size_t size);

enum { MOST = 1 << 16, KEEP = 20000, PLACES = 1 << 16 };
typedef struct sample { uint8_t *data; size_t size; } sample;
static sample all[KEEP];
static int count;
static uint8_t hit[PLACES], seen[PLACES];
static uint64_t dice;
__attribute__((no_sanitize("coverage"))) void __sanitizer_cov_trace_pc(void) {
    static uint32_t before;
    const uint32_t at = (uint32_t)((uintptr_t)__builtin_return_address(0) * 2654435761u >> 16);
    uint8_t *h = &hit[(at ^ before) % PLACES];
    if (*h < 255) ++*h;
    before = at >> 1;
}
static uint32_t roll(uint32_t n) { dice ^= dice << 13; dice ^= dice >> 7; dice ^= dice << 17; return (uint32_t)(dice >> 20) % n; }
static void keep(const uint8_t *d, size_t n) {
    if (count == KEEP) return;
    all[count].data = malloc(n + 1);
    memcpy(all[count].data, d, n);
    all[count++].size = n;
}
static int fresh(void) {                                         /* how often counts in steps, not exactly */
    int new = 0;
    for (int i = 0; i < PLACES; ++i) if (hit[i]) {
        const uint8_t h = hit[i] < 4 ? 1 << (hit[i] - 1) : hit[i] < 8 ? 8 : hit[i] < 16 ? 16 : hit[i] < 32 ? 32 : hit[i] < 128 ? 64 : 128;
        if (h & ~seen[i]) { seen[i] |= h; new = 1; }
    }
    return new;
}
static size_t change(uint8_t *b, size_t n) {
    static const uint32_t odd[] = {0, 1, 0x7f, 0x80, 0xff, 0x100, 0x7fff, 0x8000, 0xffff, 0x7fffffff, 0x80000000, 0xffffffff, 0x7fffffff / 8, 0xfffffff0};
    for (int k = 1 + (int)roll(6); k > 0; --k) {
        const uint32_t at = n ? roll((uint32_t)n) : 0;
        switch (roll(9)) {
            case 0: if (n) b[at] ^= (uint8_t)(1 << roll(8)); break;
            case 1: if (n) b[at] = (uint8_t)roll(256); break;
            case 2: if (n) b[at] += (uint8_t)(roll(35) - 17); break;
            case 3: if (n >= 4) memcpy(b + roll((uint32_t)n - 3), &odd[roll(14)], roll(2) ? 4 : 2); break;
            case 4: n = at; break;                               /* cut off */
            case 5: { const size_t l = 1 + roll(32), to = n ? roll((uint32_t)n) : 0; if (at + l <= n && to + l <= n) memmove(b + to, b + at, l); break; }
            case 6: { const size_t l = 1 + roll(64); if (n + l <= MOST) { memmove(b + at + l, b + at, n - at); if (roll(2)) memset(b + at, (int)roll(256), l); n += l; } break; }
            case 7: { const size_t l = 1 + roll(64); if (at + l <= n) { memmove(b + at, b + at + l, n - at - l); n -= l; } break; }
            default: { const sample *s = &all[roll((uint32_t)count)]; if (s->size && n) { const size_t from = roll((uint32_t)s->size), l = s->size - from < n - at ? s->size - from : n - at; memcpy(b + at, s->data + from, l ? 1 + roll((uint32_t)l) : 0); } }
        }
    }
    return n;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    dice = argc > 3 ? strtoull(argv[3], NULL, 10) * 0x9e3779b97f4a7c15ull | 1 : 0x9e3779b97f4a7c15ull;
    static uint8_t b[MOST + 128];
    char name[MAX_PATH];
    WIN32_FIND_DATAA f;
    snprintf(name, sizeof name, "%s\\*", argv[1]);
    const HANDLE list = FindFirstFileA(name, &f);
    if (list == INVALID_HANDLE_VALUE) return 2;
    do {
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        snprintf(name, sizeof name, "%s\\%s", argv[1], f.cFileName);
        FILE *in = fopen(name, "rb");
        if (!in) continue;
        keep(b, fread(b, 1, MOST, in));
        fclose(in);
    } while (FindNextFileA(list, &f));
    FindClose(list);
    /* The present input lies in a mapped file, which outlives a crash. */
    uint8_t *note = NULL;
    if (argc > 4) {
        const HANDLE file = CreateFileA(argv[4], GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
        const HANDLE map = CreateFileMappingA(file, NULL, PAGE_READWRITE, 0, MOST + 132, NULL);
        note = map ? MapViewOfFile(map, FILE_MAP_WRITE, 0, 0, 0) : NULL;
    }
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (!count) keep((const uint8_t *)"", 0);
    const int samples = count;
    const ULONGLONG end = GetTickCount64() + strtoull(argv[2], NULL, 10) * 1000;
    ULONGLONG slowest = 0;
    unsigned long long runs = 0;
    for (; GetTickCount64() < end; ++runs) {
        const sample *s = runs < (unsigned)samples ? &all[runs] : &all[roll(3) ? roll((uint32_t)count) : (uint32_t)count - 1 - roll((uint32_t)(count < 40 ? count : 40))];
        size_t n = s->size;
        memcpy(b, s->data, n);
        if (runs >= (unsigned)samples) n = change(b, n);
        if (note) { memcpy(note + 4, b, n); const uint32_t l = (uint32_t)n; memcpy(note, &l, 4); }
        memset(hit, 0, sizeof hit);
        const ULONGLONG t = GetTickCount64();
        fuzz_one(b, n);
        const ULONGLONG took = GetTickCount64() - t;
        if (took > slowest) slowest = took;
        if (fresh() && runs >= (unsigned)samples) keep(b, n);
    }
    int places = 0;
    for (int i = 0; i < PLACES; ++i) places += seen[i] != 0;
    printf("%llu inputs, %d samples became %d, %d places, slowest %llu ms\n", runs, samples, count, places, slowest);
    return 0;
}
