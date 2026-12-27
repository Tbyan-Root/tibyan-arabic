/* shaping.c — ربط الحروف العربية ولام-ألف لأشكال العرض */
#include "internal.h"

static void emit(ta_writer *w, uint32_t cp, size_t src_offset,
                 size_t *map, size_t map_cap)
{
    char buf[4];
    size_t n = ta_utf8_encode(cp, buf);
    if (map) {
        for (size_t k = 0; k < n; k++)
            if (w->len + k < map_cap) map[w->len + k] = src_offset;
    }
    ta_writer_cp(w, cp);
}

static int joining_of(uint32_t cp)
{
    int t = TA_JOIN_NONE;
    (void)ta_joining_type(NULL, cp, &t);
    return t;
}

static int is_alef_variant(uint32_t cp)
{
    return cp == 0x0622u || cp == 0x0623u || cp == 0x0625u || cp == 0x0627u;
}

/* لام-ألف: منعزلة ونهائية لكل متغير ألف */
static uint32_t lam_alef(uint32_t alef, int final_form)
{
    switch (alef) {
    case 0x0622: return final_form ? 0xFEF6u : 0xFEF5u; /* لآ */
    case 0x0623: return final_form ? 0xFEF8u : 0xFEF7u; /* لأ */
    case 0x0625: return final_form ? 0xFEFAu : 0xFEF9u; /* لإ */
    default:     return final_form ? 0xFEFCu : 0xFEFBu; /* لا */
    }
}

/* نقطة الترميز الدالة التالية بعد pos (تخطّي علامات التشكيل فقط).
 * يُرجع 1 ويملأ cp/offset، أو 0 عند نهاية النص، أو كود خطأ سالبًا. */
static int next_significant(const char *in, size_t pos,
                            uint32_t *cp, size_t *offset)
{
    size_t i = pos;
    while (in[i] != '\0') {
        size_t len;
        int st = ta_utf8_decode(in + i, cp, &len);
        if (st != TA_OK) return -st;
        if (!ta_is_diacritic(*cp)) {
            *offset = i;
            return 1;
        }
        i += len;
    }
    return 0;
}

static int shape_impl(const char *in, char *out, size_t cap, size_t *out_len,
                      size_t *map, size_t map_cap, size_t *map_len)
{
    if (!in || !out_len) return TA_ERR_NULL;
    if (map_len) *map_len = 0;
    *out_len = 0;
    ta_writer w;
    ta_writer_init(&w, out, cap);
    size_t i = 0;
    uint32_t prev_cp = 0; /* آخر نقطة دالة (غير علامة تشكيل) */
    int have_prev = 0;

    while (in[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st;

        /* لام + ألف (مع علامات أو ZWJ بينهما) = مقطع واحد */
        if (cp == 0x0644u) {
            size_t j = i + len;
            uint32_t ncp = 0;
            size_t nlen = 0;
            int found = 0;
            while (in[j] != '\0') {
                st = ta_utf8_decode(in + j, &ncp, &nlen);
                if (st != TA_OK) return st;
                if (ta_is_diacritic(ncp) || ncp == 0x200Du) { j += nlen; continue; }
                found = 1;
                break;
            }
            if (found && is_alef_variant(ncp)) {
                int joins_prev = have_prev &&
                    (prev_cp == 0x200Du || joining_of(prev_cp) == TA_JOIN_DUAL);
                emit(&w, lam_alef(ncp, joins_prev), i, map, map_cap);
                /* العلامات بين اللام والألف تبقى بعد المقطع */
                size_t k = i + len;
                while (k < j) {
                    uint32_t mcp;
                    size_t mlen;
                    (void)ta_utf8_decode(in + k, &mcp, &mlen);
                    if (ta_is_diacritic(mcp)) emit(&w, mcp, k, map, map_cap);
                    k += mlen;
                }
                prev_cp = ncp; /* الألف لا يتصل بالتالي */
                have_prev = 1;
                i = j + nlen;
                continue;
            }
        }

        if (cp >= 0x0621u && cp <= 0x064Au && cp != 0x0640u) {
            int jt = joining_of(cp);
            int joins_prev = 0, joins_next = 0;
            if (jt != TA_JOIN_NONE && have_prev) {
                if (prev_cp == 0x200Du) joins_prev = 1;
                else if (joining_of(prev_cp) == TA_JOIN_DUAL) joins_prev = 1;
            }
            uint32_t ncp;
            size_t noff;
            int has_next = next_significant(in, i + len, &ncp, &noff);
            if (has_next < 0) return -has_next;
            if (has_next && jt != TA_JOIN_NONE) {
                if (ncp == 0x200Du) joins_next = 1; /* ZWJ يفرض الربط */
                else if (jt == TA_JOIN_DUAL && joining_of(ncp) != TA_JOIN_NONE)
                    joins_next = 1;
            }
            uint32_t forms[4];
            (void)ta_arabic_forms(NULL, cp, forms);
            int idx = joins_prev && joins_next ? 2
                      : joins_prev            ? 3
                      : joins_next            ? 1
                                              : 0;
            emit(&w, forms[idx], i, map, map_cap);
        } else {
            emit(&w, cp, i, map, map_cap);
        }

        if (!ta_is_diacritic(cp)) {
            prev_cp = cp;
            have_prev = 1;
        }
        i += len;
    }

    if (map_len) *map_len = w.len;
    int st = ta_writer_finish(&w, out_len);
    if (st != TA_OK) return st;
    if (map && map_cap < w.len) return TA_ERR_CAPACITY;
    return TA_OK;
}

int ta_shape(const ta_context *ctx, const char *in,
             char *out, size_t cap, size_t *out_len)
{
    (void)ctx;
    return shape_impl(in, out, cap, out_len, NULL, 0, NULL);
}

int ta_shape_map(const ta_context *ctx, const char *in,
                 char *out, size_t cap, size_t *out_len,
                 size_t *map, size_t map_cap, size_t *map_len)
{
    (void)ctx;
    if (!map_len) return TA_ERR_NULL;
    return shape_impl(in, out, cap, out_len, map, map_cap, map_len);
}
