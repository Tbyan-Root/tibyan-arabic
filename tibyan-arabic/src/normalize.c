/* normalize.c — التطبيع بأعلام قابلة للتركيب */
#include "internal.h"

/* تحويل نقطة ترميز واحدة؛ يُرجع 0 إن حُذفت */
static uint32_t map_cp(uint32_t cp, unsigned flags)
{
    if ((flags & TA_NORM_STRIP_DIACRITICS) && ta_is_diacritic(cp)) return 0;
    if ((flags & TA_NORM_STRIP_TATWEEL) && cp == 0x0640u) return 0;
    if ((flags & TA_NORM_STRIP_INVISIBLE) && ta_is_invisible(cp)) return 0;
    if (flags & TA_NORM_UNIFY_ALEF) {
        if (cp == 0x0623u || cp == 0x0625u || cp == 0x0622u || cp == 0x0671u)
            cp = 0x0627u;
    }
    if ((flags & TA_NORM_UNIFY_YEH) && cp == 0x0649u) cp = 0x064Au;
    if ((flags & TA_NORM_UNIFY_TEH) && cp == 0x0629u) cp = 0x0647u;
    if (flags & TA_NORM_DIGITS_TO_ASCII) {
        if (cp >= 0x0660u && cp <= 0x0669u) cp = (uint32_t)'0' + (cp - 0x0660u);
        else if (cp >= 0x06F0u && cp <= 0x06F9u) cp = (uint32_t)'0' + (cp - 0x06F0u);
    } else if (flags & TA_NORM_DIGITS_TO_ARABIC) {
        if (cp >= '0' && cp <= '9') cp = 0x0660u + (cp - (uint32_t)'0');
    }
    return cp;
}

int ta_normalize(const ta_context *ctx, const char *in, unsigned flags,
                 char *out, size_t cap, size_t *out_len)
{
    (void)ctx;
    if (!in || !out_len) return TA_ERR_NULL;
    *out_len = 0;

    /* حدود القصّ: أول وآخر بايت غير فراغي (إن طُلب القصّ) */
    size_t start = 0, end = 0, i = 0;
    int seen_non_ws = 0;
    while (in[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st;
        if (!ta_is_whitespace(cp)) {
            if (!seen_non_ws) { start = i; seen_non_ws = 1; }
            end = i + len;
        }
        i += len;
    }
    if (!(flags & TA_NORM_TRIM)) { start = 0; end = i; }
    if (!seen_non_ws && (flags & TA_NORM_TRIM)) { start = end = i; }

    ta_writer w;
    ta_writer_init(&w, out, cap);
    int pending_space = 0; /* فراغات مضغوطة تنتظر ما بعدها */
    i = start;
    while (i < end) {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st; /* لا يحدث: تحققنا أعلاه */
        i += len;
        cp = map_cp(cp, flags);
        if (cp == 0) continue;
        if ((flags & TA_NORM_COLLAPSE_WS) && ta_is_whitespace(cp)) {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            ta_writer_cp(&w, ' ');
            pending_space = 0;
        }
        ta_writer_cp(&w, cp);
    }
    if (pending_space && !(flags & TA_NORM_TRIM))
        ta_writer_cp(&w, ' '); /* متتالية أخيرة بلا قصّ: مسافة واحدة */
    return ta_writer_finish(&w, out_len);
}
