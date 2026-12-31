#ifdef malloc
#undef malloc
#undef calloc
#undef realloc
#undef free
#endif
#include <windows.h>
#include <string.h>
#include <stdint.h>
typedef struct head { size_t size, all; } head;
enum { PAGE = 4096, KEPT = 512 };
static void *old[KEPT]; static volatile LONG turn;
/* [page with head][...... data][page that cannot be touched] */
void *g_malloc(size_t n) {
    if (n > (size_t)3 << 30) return NULL;
    const size_t room = (n + PAGE - 1) / PAGE * PAGE + PAGE;
    char *b = VirtualAlloc(NULL, room + PAGE, MEM_RESERVE, PAGE_NOACCESS);
    if (!b || !VirtualAlloc(b, room, MEM_COMMIT, PAGE_READWRITE)) { if (b) VirtualFree(b, 0, MEM_RELEASE); return NULL; }
    *(head *)b = (head){n, room};
    size_t at = room - n; at &= ~(size_t)7;     /* aligned to 8; up to 7 bytes of slack hold a mark */
    char *p = b + at; if (at < PAGE) p = b + PAGE;
    memset(p, 0xAB, n); memset(p + n, 0xCD, (size_t)(b + room - (p + n)) < 8 ? (size_t)(b + room - (p + n)) : 0);
    return p;
}
static char *base(void *p) { MEMORY_BASIC_INFORMATION i; VirtualQuery(p, &i, sizeof i); return i.AllocationBase; }
void g_free(void *p) {
    if (!p) return;
    char *b = base(p); const head h = *(head *)b;
    for (char *c = (char *)p + h.size; c < b + h.all; ++c) if (*c != (char)0xCD) __builtin_trap();     /* written beyond the end */
    VirtualFree(b, h.all, MEM_DECOMMIT);                                                              /* used after free: a crash */
    void *was = InterlockedExchangePointer(&old[(unsigned)InterlockedIncrement(&turn) % KEPT], b);
    if (was) VirtualFree(was, 0, MEM_RELEASE);
}
void *g_calloc(size_t a, size_t b) { size_t n; if (__builtin_mul_overflow(a, b, &n)) return NULL; void *p = g_malloc(n); if (p) memset(p, 0, n); return p; }
void *g_realloc(void *p, size_t n) {
    if (!p) return g_malloc(n);
    void *q = g_malloc(n); if (!q) return NULL;
    const size_t was = ((head *)base(p))->size; memcpy(q, p, was < n ? was : n); g_free(p); return q;
}
char *g_strdup(const char *s) { const size_t n = strlen(s) + 1; char *p = g_malloc(n); if (p) memcpy(p, s, n); return p; }
wchar_t *g_wcsdup(const wchar_t *s) { const size_t n = (wcslen(s) + 1) * sizeof *s; wchar_t *p = g_malloc(n); if (p) memcpy(p, s, n); return p; }
