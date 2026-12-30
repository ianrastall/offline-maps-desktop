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
/* Small letters by the full rules, with which "Σ" at the end of a word becomes "ς" and "İ" keeps its dot */
void om_lower(const struct UCaseMap *rules, const char *s, size_t n, char *out, size_t size) {
    size_t i = 0;
    for (; i < n && i + 1 < size && (unsigned char)s[i] < 128; ++i) out[i] = (char)(s[i] >= 'A' && s[i] <= 'Z' ? s[i] + 32 : s[i]);
    if (i < n) {
        UErrorCode e = U_ZERO_ERROR;
        const int32_t k = ucasemap_utf8ToLower(rules, out, (int32_t)size, s, (int32_t)n, &e);
        i = U_SUCCESS(e) && k < (int32_t)size ? (size_t)k : 0;
    }
    out[i] = 0;
}
/* The same as Offline Maps writes it into its index, where it looks for the very same letters */
static bool next_stored(const struct UCaseMap *rules, const char **p, char *out, size_t size) {
    char low[1024];
    int32_t begin = -1, i = 0;
    const char *s = *p;
    for (;;) {
        const int32_t before = i;
        UChar32 c = -1;
        if (s[i]) U8_NEXT(s, i, -1, c);
        if (c >= 0 && in_word(c)) { if (begin < 0) begin = before; continue; }
        if (begin >= 0) { i = before; break; }
        if (!s[i]) { *p = s + i; return false; }
    }
    *p = s + i;
    om_lower(rules, s + begin, (size_t)(i - begin), low, sizeof low);
    size_t n = 0;
    for (int32_t k = 0; low[k];) {
        UChar32 c;
        char one[8];
        U8_NEXT(low, k, -1, c);
        const size_t more = c < 0 ? 0 : plain(c, false, one);
        if (n + more < size) { memcpy(out + n, one, more); n += more; }
    }
    out[n] = 0;
    return true;
}
static void canonical(const struct UCaseMap *rules, const char *text, bool typed, char *out, size_t size) {
    char word[1024];
    size_t n = 0;
    *out = 0;
    while (rules ? next_stored(rules, &text, word, sizeof word) : om_next_word(&text, typed, word, sizeof word)) {
        const char *s = word;
        for (size_t i = 0; i < sizeof abbreviations / sizeof *abbreviations; ++i) if (!strcmp(abbreviations[i].full, word)) { s = abbreviations[i].brief; break; }
        const size_t k = strlen(s);
        if (n + k + 2 > size) return;
        if (n) out[n++] = ' ';
        memcpy(out + n, s, k + 1);
        n += k;
    }
}
void om_canonical(const char *text, bool typed, char *out, size_t size) { canonical(NULL, text, typed, out, size); }
void om_canonical_stored(const struct UCaseMap *rules, const char *text, char *out, size_t size) { canonical(rules, text, false, out, size); }
bool om_is_dense(const char *word) {
    for (int32_t i = 0; word[i];) { UChar32 c; U8_NEXT(word, i, -1, c); if (c >= 0 && dense(c)) return true; }
    return false;
}

/* For the index: every word, and after it the other ways to write it */
static size_t also(char *out, size_t n, size_t size, const char *word, size_t length, const char *end) {
    const size_t k = strlen(end);
    if (n + length + k + 2 > size) return n;
    if (n) out[n++] = ' ';
    memcpy(out + n, word, length);
    memcpy(out + n + length, end, k + 1);
    return n + length + k;
}
static size_t endings(char *out, size_t n, size_t size, const char *word) {
    /* "Hauptstrasse" is "Hauptstr." as well, and "Kerkstraat" is "Kerkstr." */
    static const char *const full[] = {"strasse", "straat"};
    const size_t k = strlen(word);
    for (int32_t i = 0; i < 2; ++i) { const size_t e = strlen(full[i]); if (k >= e + 2 && !strcmp(word + k - e, full[i])) n = also(out, n, size, word, k - e, "str"); }
    if (k >= 5 && !strcmp(word + k - 3, "str")) for (int32_t i = 0; i < 2; ++i) n = also(out, n, size, word, k - 3, full[i]);
    return n;
}
size_t om_expand(const char *text, char *out, size_t n, size_t size) {
    char word[1024], typed[1024];
    const char *twin = text;
    while (om_next_word(&text, false, word, sizeof word)) {
        om_next_word(&twin, true, typed, sizeof typed);
        if (strcmp(word, typed)) n = also(out, endings(out, n, size, typed), size, typed, strlen(typed), "");
        n = also(out, n, size, word, strlen(word), "");
        for (size_t i = 0; i < sizeof abbreviations / sizeof *abbreviations; ++i) {
            if (!strcmp(abbreviations[i].full, word)) n = also(out, n, size, "", 0, abbreviations[i].brief);
            else if (!strcmp(abbreviations[i].brief, word)) n = also(out, n, size, "", 0, abbreviations[i].full);
        }
        n = endings(out, n, size, word);
        if (!om_is_dense(word)) continue;
        int32_t letters_in = 0, before = 0, middle = 0;                /* every two neighbours */
        for (int32_t i = 0; word[i];) { U8_FWD_1(word, i, -1); ++letters_in; }
        for (int32_t i = 0, k = 0; letters_in >= 3 && word[i]; ++k) {
            U8_FWD_1(word, i, -1);
            if (k) n = also(out, n, size, word + before, (size_t)(i - before), "");
            before = middle;
            middle = i;
        }
    }
    return n;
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
const char *om_category_said(const char *category) {
    for (size_t i = 0; i < sizeof synonyms / sizeof *synonyms; ++i) if (!strcmp(synonyms[i].category, category)) return synonyms[i].words;
    return category;
}
void om_category_words(const char *category, char *out, size_t size) {
    om_canonical(om_category_said(category), false, out, size);          /* an underscore parts words */
}

int32_t om_offer_count(void) { return sizeof regions / sizeof *regions; }
om_offer om_offer_at(int32_t i) {
    if (i < 0 || i >= om_offer_count()) return (om_offer){0};
    return (om_offer){regions[i].id, regions[i].name, regions[i].country, regions[i].continent, regions[i].url, {regions[i].bytes[0], regions[i].bytes[1], regions[i].bytes[2], regions[i].bytes[3]}, regions[i].outer[0], regions[i].outer[1], regions[i].outer[2], regions[i].outer[3]};
}
int32_t om_offer_find(const char *id) {
    int32_t low = 0, high = om_offer_count();
    while (low < high) {
        const int32_t at = (low + high) / 2, c = strcmp(regions[at].id, id);
        if (!c) return at;
        if (c < 0) low = at + 1; else high = at;
    }
    return -1;
}
bool om_offer_holds(int32_t i, const double at[4]) {
    const double *o = regions[i].outer;
    return o[0] <= at[0] && o[1] <= at[1] && o[2] >= at[2] && o[3] >= at[3] && at[0] < at[2] && at[1] < at[3];
}
bool om_offer_fits(int32_t i, const double at[4]) {
    if (i < 0 || i >= om_offer_count()) return false;
    bool ok = om_offer_holds(i, at);
    for (int32_t k = 0; k < regions[i].count; ++k) ok = ok && at[0] <= regions[i].points[k][0] && regions[i].points[k][0] <= at[2] && at[1] <= regions[i].points[k][1] && regions[i].points[k][1] <= at[3];
    return ok;
}

void om_region_label(const char *id, char *out, size_t size) {
    const int32_t at = om_offer_find(id);
    snprintf(out, size, "%s", id);
    if (at < 0) return;
    const char *country = !strcmp(regions[at].country, "United States") ? "USA" : regions[at].country, *name = regions[at].name;
    if (!strcmp(name, regions[at].country) || !strncmp(name, "All of ", 7)) snprintf(out, size, "%s", country);
    else snprintf(out, size, "%s, %s", name, country);
}
