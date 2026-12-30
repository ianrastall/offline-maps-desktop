/* How names and what is typed are compared: small letters without marks, and "Street" the same as "St". */
#include "internal.h"
#include "words.inc"
#include "regions.inc"
#include <icu.h>
#include <stdio.h>
#include <string.h>

static bool in_word(UChar32 c) {
    if (c < 128) return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    return u_isUAlphabetic(c) || (U_GET_GC_MASK(c) & U_GC_N_MASK) != 0;
}
/* Chinese, Japanese and Korean, which are written without spaces between words */
static bool dense(UChar32 c) {
    return (c >= 0x1100 && c <= 0x11ff) || (c >= 0x3040 && c <= 0x30ff) || (c >= 0x3130 && c <= 0x318f) || (c >= 0x3400 && c <= 0x4dbf) || (c >= 0x4e00 && c <= 0x9fff) ||
        (c >= 0xac00 && c <= 0xd7af) || (c >= 0xf900 && c <= 0xfaff) || (c >= 0x20000 && c <= 0x2fa1f);
}
static size_t plain(UChar32 c, bool typed, char *out) {
    c = c < 128 ? (c >= 'A' && c <= 'Z' ? c + 32 : c) : u_tolower(c);
    if (c >= 128) {
        int32_t low = 0, high = sizeof letters / sizeof *letters;
        while (low < high) {
            const int32_t at = (low + high) / 2;
            if (letters[at].letter == c) { const char *s = typed ? letters[at].typed : letters[at].plain; const size_t n = strlen(s); memcpy(out, s, n); return n; }
            if (letters[at].letter < c) low = at + 1; else high = at;
        }
    }
    int32_t n = 0;
    U8_APPEND_UNSAFE(out, n, c);
    return (size_t)n;
}
bool om_next_word(const char **p, bool typed, char *out, size_t size) {
    const char *s = *p;
    int32_t i = 0;
    size_t n = 0;
    bool any = false;
    for (;;) {
        const int32_t before = i;
        if (!s[i]) break;
        UChar32 c;
        U8_NEXT(s, i, -1, c);
        if (c < 0 || !in_word(c)) { if (any) { i = before; break; } continue; }
        any = true;
        char one[8];
        const size_t k = plain(c, typed, one);
        if (n + k < size) { memcpy(out + n, one, k); n += k; }
    }
    out[n] = 0;
    *p = s + i;
    return any;
}
void om_canonical(const char *text, bool typed, char *out, size_t size) {
    char word[OM_WORD];
    size_t n = 0;
    *out = 0;
    while (om_next_word(&text, typed, word, sizeof word)) {
        const char *s = word;
        for (size_t i = 0; i < sizeof abbreviations / sizeof *abbreviations; ++i) if (!strcmp(abbreviations[i].full, word)) { s = abbreviations[i].brief; break; }
        const size_t k = strlen(s);
        if (n + k + 2 > size) return;
        if (n) out[n++] = ' ';
        memcpy(out + n, s, k + 1);
        n += k;
    }
}
bool om_is_dense(const char *word) {
    for (int32_t i = 0; word[i];) { UChar32 c; U8_NEXT(word, i, -1, c); if (c >= 0 && dense(c)) return true; }
    return false;
}

typedef struct text { char *s; size_t n, size; } text;
static void put(text *t, const char *s) { const size_t k = strlen(s); if (t->n + k < t->size) { memcpy(t->s + t->n, s, k + 1); t->n += k; } }
/* One word of the query and those that mean the same, for the index of words */
static void term(text *t, const char *word, bool begins) {
    put(t, t->n ? " AND (\"" : "(\"");
    put(t, word);
    put(t, begins ? "\"*" : "\"");
    for (size_t i = 0; i < sizeof abbreviations / sizeof *abbreviations; ++i) {
        const char *other = !strcmp(abbreviations[i].full, word) ? abbreviations[i].brief : !strcmp(abbreviations[i].brief, word) ? abbreviations[i].full : NULL;
        if (!other) continue;
        put(t, " OR \"");
        put(t, other);
        put(t, begins ? "\"*" : "\"");
    }
    put(t, ")");
}
/* Every word must be there, and the last may be a beginning. The index holds dense words as pairs of letters. */
int32_t om_match(const char *query, int32_t most, char *out, size_t size) {
    text t = {out, 0, size};
    char word[OM_WORD], next[OM_WORD];
    int32_t count = 0;
    *out = 0;
    bool more = om_next_word(&query, false, word, sizeof word);
    while (more && count < most) {
        more = om_next_word(&query, false, next, sizeof next);
        int32_t starts[OM_WORD + 1], letters_in = 0;
        for (int32_t i = 0; word[i];) { starts[letters_in++] = i; U8_FWD_1(word, i, -1); starts[letters_in] = i; }
        const bool is_dense = om_is_dense(word), last = !more || count + 1 >= most;
        if (is_dense && letters_in >= 3) {
            for (int32_t i = 0; i + 1 < letters_in && count < most; ++i, ++count) {
                char pair[16];
                const size_t n = (size_t)(starts[i + 2] - starts[i]);
                memcpy(pair, word + starts[i], n);
                pair[n] = 0;
                term(&t, pair, last && i + 2 == letters_in);
            }
        } else { term(&t, word, last && (letters_in >= 2 || is_dense)); ++count; }
        memcpy(word, next, sizeof word);
    }
    return count;
}
void om_category_words(const char *category, char *out, size_t size) {
    for (size_t i = 0; i < sizeof synonyms / sizeof *synonyms; ++i) if (!strcmp(synonyms[i].category, category)) { om_canonical(synonyms[i].words, false, out, size); return; }
    om_canonical(category, false, out, size);          /* an underscore parts words */
}

void om_region_label(const char *id, char *out, size_t size) {
    int32_t low = 0, high = sizeof regions / sizeof *regions;
    snprintf(out, size, "%s", id);
    while (low < high) {
        const int32_t at = (low + high) / 2, c = strcmp(regions[at].id, id);
        if (!c) {
            const char *country = !strcmp(regions[at].country, "United States") ? "USA" : regions[at].country, *name = regions[at].name;
            if (!strcmp(name, regions[at].country) || !strncmp(name, "All of ", 7)) snprintf(out, size, "%s", country);
            else snprintf(out, size, "%s, %s", name, country);
            return;
        }
        if (c < 0) low = at + 1; else high = at;
    }
}
