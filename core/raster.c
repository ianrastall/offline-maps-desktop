/* Exact coverage with signed areas. Each edge writes into a row how the cover changes from pixel to pixel; adding that up
   from the left gives the cover. Shapes that touch leave no seam, and what lies on top of itself counts once. */
#include "internal.h"
#include <emmintrin.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

bool om_cover_open(om_cover *c, int32_t width, int32_t height) {
    *c = (om_cover){.width = width, .height = height, .top = height, .bottom = -1};
    c->cells = calloc((size_t)(width + 8) * height, sizeof *c->cells);
    c->left = malloc((size_t)height * 2 * sizeof *c->left);
    if (!c->cells || !c->left) { om_cover_close(c); return false; }
    c->right = c->left + height;
    for (int32_t i = 0; i < height; ++i) { c->left[i] = width + 2; c->right[i] = -1; }
    return true;
}
void om_cover_close(om_cover *c) {
    free(c->cells);
    free(c->left);
    *c = (om_cover){0};
}

/* An edge whose x is within 0 and the width */
static void edge_inside(om_cover *c, float x0, float y0, float x1, float y1) {
    if (y0 == y1) return;
    float turn = 1;
    if (y0 > y1) { float t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; turn = -1; }
    if (y1 <= 0 || y0 >= c->height) return;
    const float slope = (x1 - x0) / (y1 - y0), low = x0 < x1 ? x0 : x1, high = x0 < x1 ? x1 : x0;
    float x = x0;
    if (y0 < 0) { x -= y0 * slope; y0 = 0; }
    if (y1 > c->height) y1 = (float)c->height;
    const int32_t first = (int32_t)y0, last = (int32_t)ceilf(y1);
    if (first < c->top) c->top = first;
    if (last - 1 > c->bottom) c->bottom = last - 1;
    for (int32_t y = first; y < last; ++y) {
        const float from = y0 > y ? y0 : (float)y, to = y1 < y + 1 ? y1 : (float)(y + 1), dy = to - from;
        float next = x + slope * dy;
        next = next < low ? low : next > high ? high : next;
        const float d = dy * turn, a = x < next ? x : next, b = x < next ? next : x, af = floorf(a), bc = ceilf(b);
        const int32_t ai = (int32_t)af, bi = (int32_t)bc;
        float *row = c->cells + (size_t)y * (c->width + 8);
        if (ai < c->left[y]) c->left[y] = ai;
        if (bi > c->right[y]) c->right[y] = bi;
        if (ai + 1 > c->right[y]) c->right[y] = ai + 1;
        if (bi <= ai + 1) {
            const float m = .5f * (a + b) - af;
            row[ai] += d - d * m;
            row[ai + 1] += d * m;
        } else {
            const float s = 1 / (b - a), f0 = 1 - (a - af), f1 = b - bc + 1, a0 = .5f * s * f0 * f0, am = .5f * s * f1 * f1;
            row[ai] += d * a0;
            if (bi == ai + 2) row[ai + 1] += d * (1 - a0 - am);
            else {
                const float a1 = s * (f0 + .5f);
                row[ai + 1] += d * (a1 - a0);
                for (int32_t i = ai + 2; i < bi - 1; ++i) row[i] += d * s;
                row[bi - 1] += d * (1 - (a1 + (float)(bi - ai - 3) * s) - am);
            }
            row[bi] += d * am;
        }
        x = next;
    }
}

/* An edge right of the square: the shape goes on to the last pixel. */
static void edge_beyond(om_cover *c, float y0, float y1) {
    const float low = fmaxf(0, y0 < y1 ? y0 : y1), high = fminf((float)c->height, y0 < y1 ? y1 : y0);
    for (int32_t y = (int32_t)low; y < (int32_t)ceilf(high); ++y) c->right[y] = c->width;
}
/* What lies to the left still covers everything right of it. */
void om_cover_edge(om_cover *c, float x0, float y0, float x1, float y1) {
    const float w = (float)c->width;
    if ((y0 <= 0 && y1 <= 0) || (y0 >= c->height && y1 >= c->height)) return;
    if (x0 >= w && x1 >= w) { edge_beyond(c, y0, y1); return; }
    if (x0 <= 0 && x1 <= 0) { edge_inside(c, 0, y0, 0, y1); return; }
    if (x0 >= 0 && x1 >= 0 && x0 <= w && x1 <= w) { edge_inside(c, x0, y0, x1, y1); return; }
    const float slope = (y1 - y0) / (x1 - x0);
    float x = x0, y = y0;
    const float stops[2] = {x0 < x1 ? 0 : w, x0 < x1 ? w : 0};
    for (int32_t i = 0; i < 3; ++i) {
        float to = x1, down = y1;
        if (i < 2) {
            to = stops[i];
            if (x0 < x1 ? to <= x || to >= x1 : to >= x || to <= x1) continue;
            down = y0 + (to - x0) * slope;
        }
        const float middle = (x + to) / 2;
        if (middle <= 0) edge_inside(c, 0, y, 0, down);
        else if (middle < w) edge_inside(c, x, y, to, down);
        else edge_beyond(c, y, down);
        x = to;
        y = down;
        if (to == x1) break;
    }
}

static uint32_t mix(uint32_t under, uint32_t over, uint32_t a) {
    const uint32_t b = 256 - a;
    const uint32_t odd = ((under >> 8 & 0xff) * b + (over >> 8 & 0xff) * a + 128) >> 8;
    const uint32_t red = ((under >> 16 & 0xff) * b + (over >> 16 & 0xff) * a + 128) >> 8, blue = ((under & 0xff) * b + (over & 0xff) * a + 128) >> 8;
    return 0xff000000u | red << 16 | odd << 8 | blue;
}
static uint32_t share(float sum, float alpha) {
    const float s = fabsf(sum);
    return (uint32_t)((s < 1 ? s : 1) * alpha * 256 + .5f);
}
/* Four at a time and in the same order as below, so that both give the same pixels */
static float block(float *v, uint32_t *pixels, int32_t n, float carry, uint32_t color, float alpha) {
    const float a = v[0], b = v[1] + v[0], c = (v[2] + v[1]) + v[0], d = (v[3] + v[2]) + (v[1] + v[0]);
    const float sums[4] = {a + carry, b + carry, c + carry, d + carry};
    for (int32_t i = 0; i < n; ++i) pixels[i] = mix(pixels[i], color, share(sums[i], alpha));
    v[0] = v[1] = v[2] = v[3] = 0;
    return sums[3];
}
/* `cells` has room for whole groups of four. */
void om_paint_row_c(float *cells, uint32_t *pixels, int32_t count, uint32_t color, float alpha) {
    float carry = 0;
    for (int32_t i = 0; i < count; i += 4) carry = block(cells + i, pixels + i, count - i < 4 ? count - i : 4, carry, color, alpha);
}

void om_paint_row_sse(float *cells, uint32_t *pixels, int32_t count, uint32_t color, float alpha) {
    const __m128 zero = _mm_setzero_ps(), one = _mm_set1_ps(1), positive = _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff));
    const __m128 scale = _mm_set1_ps(alpha), many = _mm_set1_ps(256), half = _mm_set1_ps(.5f);
    const __m128i none = _mm_setzero_si128(), full = _mm_set1_epi16(256), round = _mm_set1_epi16(128), solid = _mm_set1_epi32((int)(0xff000000u | color));
    const __m128i over = _mm_unpacklo_epi8(solid, none);
    __m128 carry = zero;
    int32_t i = 0;
    for (; i + 4 <= count; i += 4) {
        __m128 v = _mm_loadu_ps(cells + i);
        if (_mm_movemask_ps(_mm_cmpneq_ps(v, zero)) == 0) {
            const float c = fabsf(_mm_cvtss_f32(carry));
            if (c * alpha < 1 / 520.0f) continue;
            if (c >= 1 && alpha == 1) { _mm_storeu_si128((__m128i *)(pixels + i), solid); continue; }
        } else _mm_storeu_ps(cells + i, zero);
        v = _mm_add_ps(v, _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 4)));
        v = _mm_add_ps(v, _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 8)));
        v = _mm_add_ps(v, carry);
        carry = _mm_shuffle_ps(v, v, 0xff);
        const __m128i a = _mm_cvttps_epi32(_mm_add_ps(_mm_mul_ps(_mm_mul_ps(_mm_min_ps(_mm_and_ps(v, positive), one), scale), many), half));
        const __m128i pair = _mm_or_si128(a, _mm_slli_epi32(a, 16));
        const __m128i low = _mm_unpacklo_epi32(pair, pair), high = _mm_unpackhi_epi32(pair, pair);
        const __m128i under = _mm_loadu_si128((const __m128i *)(pixels + i));
        const __m128i l = _mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(_mm_unpacklo_epi8(under, none), _mm_sub_epi16(full, low)), _mm_mullo_epi16(over, low)), round);
        const __m128i h = _mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(_mm_unpackhi_epi8(under, none), _mm_sub_epi16(full, high)), _mm_mullo_epi16(over, high)), round);
        _mm_storeu_si128((__m128i *)(pixels + i), _mm_packus_epi16(_mm_srli_epi16(l, 8), _mm_srli_epi16(h, 8)));
    }
    if (i < count) block(cells + i, pixels + i, count - i, _mm_cvtss_f32(carry), color, alpha);
}

void om_cover_paint(om_cover *c, uint32_t *pixels, size_t stride, uint32_t color, float alpha) {
    for (int32_t y = c->top; y <= c->bottom; ++y) {
        const int32_t left = c->left[y], right = c->right[y] + 1;
        c->left[y] = c->width + 2;
        c->right[y] = -1;
        if (right <= 0) continue;
        float *cells = c->cells + (size_t)y * (c->width + 8) + left;
        const int32_t count = (right < c->width ? right : c->width) - left;
        if (count > 0) om_paint_row_sse(cells, pixels + (size_t)y * stride + left, count, color, alpha);
        for (int32_t i = count > 0 ? count & ~3 : 0; i < right - left + 2 && left + i < c->width + 8; ++i) cells[i] = 0;
    }
    c->top = c->height;
    c->bottom = -1;
}
