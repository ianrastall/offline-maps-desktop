/* Every allocation ends at a page that cannot be touched, and a freed one is not given back for a while. */
#include <stdlib.h>
#include <string.h>
void *g_malloc(size_t); void *g_calloc(size_t, size_t); void *g_realloc(void *, size_t); void g_free(void *); char *g_strdup(const char *); wchar_t *g_wcsdup(const wchar_t *);
#define malloc g_malloc
#define calloc g_calloc
#define realloc g_realloc
#define free g_free
#define _strdup g_strdup
#define _wcsdup g_wcsdup
