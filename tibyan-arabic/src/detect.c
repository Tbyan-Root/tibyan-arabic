/* detect.c — نسبة العربية وكشف أشكال العرض */
#include "internal.h"

int ta_arabic_ratio(const ta_context *ctx, const char *in, double *ratio)
{
    (void)ctx;
    if (!in || !ratio) return TA_ERR_NULL;
    size_t arabic = 0, total = 0, i = 0;
    while (in[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st;
        total++;
        if (ta_is_arabic_letter(cp)) arabic++;
        i += len;
    }
    *ratio = total ? (double)arabic / (double)total : 0.0;
    return TA_OK;
}

int ta_has_presentation_forms(const ta_context *ctx, const char *in, int *out)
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
        if ((cp >= 0xFB50u && cp <= 0xFDFFu) ||
            (cp >= 0xFE70u && cp <= 0xFEFFu && cp != 0xFEFFu))
            *out = 1;
        i += len;
    }
    return TA_OK;
}
