/* diacritics.c — كشف التشكيل وعدّه وحذفه مع خريطة فهارس */
#include "internal.h"

int ta_has_diacritics(const ta_context *ctx, const char *in, int *out)
{
    (void)ctx;
    if (!in || !out) return TA_ERR_NULL;
    *out = 0;
    size_t i = 0;
    while (in[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st;
        if (ta_is_diacritic(cp)) *out = 1;
        i += len;
    }
    return TA_OK;
}

int ta_count(const ta_context *ctx, const char *in,
             size_t *letters, size_t *marks, size_t *codepoints)
{
    (void)ctx;
    if (!in) return TA_ERR_NULL;
    size_t l = 0, m = 0, total = 0, i = 0;
    while (in[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st;
        total++;
        if (ta_is_diacritic(cp)) m++;
        else if (ta_is_arabic_letter(cp) ||
                 (cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z'))
            l++;
        i += len;
    }
    if (letters) *letters = l;
    if (marks) *marks = m;
    if (codepoints) *codepoints = total;
    return TA_OK;
}

int ta_strip_diacritics_map(const ta_context *ctx, const char *in,
                            char *out, size_t cap, size_t *out_len,
                            size_t *map, size_t map_cap, size_t *map_len)
{
    (void)ctx;
    if (!in || !out_len || !map_len) return TA_ERR_NULL;
    *out_len = 0;
    *map_len = 0;
    ta_writer w;
    ta_writer_init(&w, out, cap);
    size_t i = 0;
    while (in[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st;
        if (!ta_is_diacritic(cp)) {
            char buf[4];
            size_t n = ta_utf8_encode(cp, buf);
            if (map) {
                for (size_t k = 0; k < n; k++) {
                    if (w.len + k < map_cap) map[w.len + k] = i;
                }
            }
            ta_writer_cp(&w, cp);
        }
        i += len;
    }
    *map_len = w.len;
    int st = ta_writer_finish(&w, out_len);
    if (st != TA_OK) return st;
    if (map && map_cap < w.len) return TA_ERR_CAPACITY;
    return TA_OK;
}
