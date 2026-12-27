/* arabic_tables.c — جداول ثابتة: تصنيف، أشكال سياقية، أنواع ربط */
#include "internal.h"

int ta_is_diacritic(uint32_t cp)
{
    /* تنوين وفتحة وضمة وكسرة وشدة وسكون ومدّة وهمزات فوقية/تحتية */
    if (cp >= 0x064Bu && cp <= 0x0655u) return 1;
    if (cp == 0x0670u) return 1;                    /* ألف خنجرية */
    if (cp >= 0x06D6u && cp <= 0x06DCu) return 1;   /* علامات قرآنية */
    if (cp >= 0x06DFu && cp <= 0x06E4u) return 1;
    if (cp == 0x06E7u || cp == 0x06E8u) return 1;
    if (cp >= 0x06EAu && cp <= 0x06EDu) return 1;
    return 0;
}

int ta_is_arabic_letter(uint32_t cp)
{
    if (cp >= 0x0621u && cp <= 0x064Au) return 1;   /* ء..ي (بدون التطويل) */
    if (cp >= 0x066Eu && cp <= 0x06D3u) return 1;   /* حروف موسّعة */
    if (cp >= 0xFB50u && cp <= 0xFDFFu) return 1;   /* أشكال عرض أ */
    if (cp >= 0xFE70u && cp <= 0xFEFDu) return 1;   /* أشكال عرض ب */
    return 0;
}

int ta_is_whitespace(uint32_t cp)
{
    if (cp == ' ' || (cp >= '\t' && cp <= '\r')) return 1;
    if (cp == 0x00A0u) return 1;
    if (cp >= 0x2000u && cp <= 0x200Au) return 1;
    if (cp == 0x202Fu || cp == 0x3000u) return 1;
    return 0;
}

int ta_is_invisible(uint32_t cp)
{
    return cp == 0x200Du || cp == 0x200Cu || cp == 0x200Fu ||
           cp == 0x200Eu || cp == 0x061Cu || cp == 0xFEFFu;
}

/* الأشكال الأربعة لكل حرف U+0621..U+064A:
 * {منعزل، أولي، وسطي، نهائي}. الحروف التي لا تتصل بالتالي:
 * أوليّها = منعزلها ووسطيّها = نهائيّها. */
static const uint32_t ta_forms[0x2A][4] = {
    {0xFE80, 0xFE80, 0xFE80, 0xFE80}, /* 0621 ء */
    {0xFE81, 0xFE81, 0xFE82, 0xFE82}, /* 0622 آ */
    {0xFE83, 0xFE83, 0xFE84, 0xFE84}, /* 0623 أ */
    {0xFE85, 0xFE85, 0xFE86, 0xFE86}, /* 0624 ؤ */
    {0xFE87, 0xFE87, 0xFE88, 0xFE88}, /* 0625 إ */
    {0xFE89, 0xFE8B, 0xFE8C, 0xFE8A}, /* 0626 ئ */
    {0xFE8D, 0xFE8D, 0xFE8E, 0xFE8E}, /* 0627 ا */
    {0xFE8F, 0xFE91, 0xFE92, 0xFE90}, /* 0628 ب */
    {0xFE93, 0xFE93, 0xFE94, 0xFE94}, /* 0629 ة */
    {0xFE95, 0xFE97, 0xFE98, 0xFE96}, /* 062A ت */
    {0xFE99, 0xFE9B, 0xFE9C, 0xFE9A}, /* 062B ث */
    {0xFE9D, 0xFE9F, 0xFEA0, 0xFE9E}, /* 062C ج */
    {0xFEA1, 0xFEA3, 0xFEA4, 0xFEA2}, /* 062D ح */
    {0xFEA5, 0xFEA7, 0xFEA8, 0xFEA6}, /* 062E خ */
    {0xFEA9, 0xFEA9, 0xFEAA, 0xFEAA}, /* 062F د */
    {0xFEAB, 0xFEAB, 0xFEAC, 0xFEAC}, /* 0630 ذ */
    {0xFEAD, 0xFEAD, 0xFEAE, 0xFEAE}, /* 0631 ر */
    {0xFEAF, 0xFEAF, 0xFEB0, 0xFEB0}, /* 0632 ز */
    {0xFEB1, 0xFEB3, 0xFEB4, 0xFEB2}, /* 0633 س */
    {0xFEB5, 0xFEB7, 0xFEB8, 0xFEB6}, /* 0634 ش */
    {0xFEB9, 0xFEBB, 0xFEBC, 0xFEBA}, /* 0635 ص */
    {0xFEBD, 0xFEBF, 0xFEC0, 0xFEBE}, /* 0636 ض */
    {0xFEC1, 0xFEC3, 0xFEC4, 0xFEC2}, /* 0637 ط */
    {0xFEC5, 0xFEC7, 0xFEC8, 0xFEC6}, /* 0638 ظ */
    {0xFEC9, 0xFECB, 0xFECC, 0xFECA}, /* 0639 ع */
    {0xFECD, 0xFECF, 0xFED0, 0xFECE}, /* 063A غ */
    {0x063B, 0x063B, 0x063B, 0x063B}, /* 063B موسّع: بلا شكل عرض */
    {0x063C, 0x063C, 0x063C, 0x063C}, /* 063C */
    {0x063D, 0x063D, 0x063D, 0x063D}, /* 063D */
    {0x063E, 0x063E, 0x063E, 0x063E}, /* 063E */
    {0x063F, 0x063F, 0x063F, 0x063F}, /* 063F */
    {0x0640, 0x0640, 0x0640, 0x0640}, /* 0640 تطويل */
    {0xFED1, 0xFED3, 0xFED4, 0xFED2}, /* 0641 ف */
    {0xFED5, 0xFED7, 0xFED8, 0xFED6}, /* 0642 ق */
    {0xFED9, 0xFEDB, 0xFEDC, 0xFEDA}, /* 0643 ك */
    {0xFEDD, 0xFEDF, 0xFEE0, 0xFEDE}, /* 0644 ل */
    {0xFEE1, 0xFEE3, 0xFEE4, 0xFEE2}, /* 0645 م */
    {0xFEE5, 0xFEE7, 0xFEE8, 0xFEE6}, /* 0646 ن */
    {0xFEE9, 0xFEEB, 0xFEEC, 0xFEEA}, /* 0647 ه */
    {0xFEED, 0xFEED, 0xFEEE, 0xFEEE}, /* 0648 و */
    {0xFEEF, 0xFEEF, 0xFEF0, 0xFEF0}, /* 0649 ى */
    {0xFEF1, 0xFEF3, 0xFEF4, 0xFEF2}  /* 064A ي */
};

int ta_arabic_forms(const ta_context *ctx, uint32_t cp, uint32_t forms[4])
{
    (void)ctx;
    if (!forms) return TA_ERR_NULL;
    if (cp >= 0x0621u && cp <= 0x064Au) {
        const uint32_t *row = ta_forms[cp - 0x0621u];
        forms[0] = row[0];
        forms[1] = row[1];
        forms[2] = row[2];
        forms[3] = row[3];
    } else {
        forms[0] = forms[1] = forms[2] = forms[3] = cp;
    }
    return TA_OK;
}

int ta_joining_type(const ta_context *ctx, uint32_t cp, int *out)
{
    (void)ctx;
    if (!out) return TA_ERR_NULL;
    if (cp == 0x0640u) { *out = TA_JOIN_DUAL; return TA_OK; } /* تطويل */
    if (cp < 0x0621u || cp > 0x064Au) { *out = TA_JOIN_NONE; return TA_OK; }
    switch (cp) {
    case 0x0621: /* ء لا يربط أبدًا */
        *out = TA_JOIN_NONE;
        break;
    case 0x0622: case 0x0623: case 0x0624: case 0x0625: /* آ أ ؤ إ */
    case 0x0627: case 0x0629:                           /* ا ة */
    case 0x062F: case 0x0630:                           /* د ذ */
    case 0x0631: case 0x0632:                           /* ر ز */
    case 0x0648: case 0x0649:                           /* و ى */
        *out = TA_JOIN_RIGHT; /* يتصل بما قبله فقط */
        break;
    default:
        *out = TA_JOIN_DUAL;
        break;
    }
    return TA_OK;
}
