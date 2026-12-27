/* compare.c — مقارنة وبحث بتكافؤ عربي (تجاهل التشكيل والمتغيرات افتراضيًا) */
#include "internal.h"
#include <stdint.h>

static int ignored(uint32_t cp, unsigned flags)
{
    if (!(flags & TA_CMP_STRICT_DIACRITICS) && ta_is_diacritic(cp)) return 1;
    if (!(flags & TA_CMP_STRICT_TATWEEL) && cp == 0x0640u) return 1;
    return 0;
}

static uint32_t equiv(uint32_t cp, unsigned flags)
{
    if (!(flags & TA_CMP_STRICT_ALEF) &&
        (cp == 0x0623u || cp == 0x0625u || cp == 0x0622u || cp == 0x0671u))
        cp = 0x0627u;
    if (!(flags & TA_CMP_STRICT_YEH) && cp == 0x0649u) cp = 0x064Au;
    if (!(flags & TA_CMP_STRICT_TEH) && cp == 0x0629u) cp = 0x0647u;
    return cp;
}

/* التالي الدال: 1 نجاح، 0 نهاية، أو -كود خطأ. يقدّم *pos لما بعد الحرف. */
static int next_sig(const char *s, size_t *pos, unsigned flags,
                    uint32_t *cp, size_t *offset)
{
    size_t i = *pos;
    while (s[i] != '\0') {
        size_t len;
        int st = ta_utf8_decode(s + i, cp, &len);
        if (st != TA_OK) return -st;
        size_t here = i;
        i += len;
        if (ignored(*cp, flags)) continue;
        *pos = i;
        if (offset) *offset = here;
        *cp = equiv(*cp, flags);
        return 1;
    }
    *pos = i;
    return 0;
}

int ta_compare(const ta_context *ctx, const char *a, const char *b,
               unsigned flags, int *result)
{
    (void)ctx;
    if (!a || !b || !result) return TA_ERR_NULL;
    size_t pa = 0, pb = 0;
    for (;;) {
        uint32_t ca = 0, cb = 0;
        int ra = next_sig(a, &pa, flags, &ca, NULL);
        if (ra < 0) return -ra;
        int rb = next_sig(b, &pb, flags, &cb, NULL);
        if (rb < 0) return -rb;
        if (ra == 0 && rb == 0) { *result = 0; return TA_OK; }
        if (ra == 0) { *result = -1; return TA_OK; }
        if (rb == 0) { *result = 1; return TA_OK; }
        if (ca != cb) { *result = ca < cb ? -1 : 1; return TA_OK; }
    }
}

int ta_search(const ta_context *ctx, const char *haystack, const char *needle,
              unsigned flags, size_t *offset)
{
    (void)ctx;
    if (!haystack || !needle || !offset) return TA_ERR_NULL;
    *offset = SIZE_MAX;
    int st = ta_utf8_validate(haystack);
    if (st != TA_OK) return st;
    st = ta_utf8_validate(needle);
    if (st != TA_OK) return st;

    /* إبرة فارغة الدلالة توجد عند الصفر */
    size_t probe = 0;
    uint32_t cp;
    if (next_sig(needle, &probe, flags, &cp, NULL) == 0) {
        *offset = 0;
        return TA_OK;
    }

    /* جرّب كل موضع بداية على حد نقطة ترميز في النص الأصلي */
    size_t start = 0;
    while (haystack[start] != '\0') {
        size_t h = start, n = 0, first = SIZE_MAX;
        int matched = 1;
        for (;;) {
            uint32_t ncp, hcp;
            size_t hoff = 0;
            int rn = next_sig(needle, &n, flags, &ncp, NULL);
            if (rn == 0) break; /* انتهت الإبرة: تطابق كامل */
            int rh = next_sig(haystack, &h, flags, &hcp, &hoff);
            if (rh == 0 || hcp != ncp) { matched = 0; break; }
            if (first == SIZE_MAX) first = hoff;
        }
        if (matched) {
            *offset = first;
            return TA_OK;
        }
        uint32_t scp;
        size_t slen;
        (void)ta_utf8_decode(haystack + start, &scp, &slen);
        start += slen;
    }
    return TA_ERR_NOT_FOUND;
}
