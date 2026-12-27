/* test_arabic.c — اختبارات ذهبية بجمل عربية حقيقية، تأكيد بايت ببايت */
#include "../src/tibyan_arabic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0, checks = 0;
#define CHECK(cond) do { \
    checks++; \
    if (!(cond)) { failures++; \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

static void check_norm(const char *in, unsigned flags, const char *expected)
{
    char buf[4096];
    size_t len = 0;
    int st = ta_normalize(NULL, in, flags, buf, sizeof buf, &len);
    checks++;
    if (st != TA_OK || len != strlen(expected) || strcmp(buf, expected) != 0) {
        failures++;
        printf("FAIL norm: st=%d len=%zu got=[%s] want=[%s]\n",
               st, len, st == TA_OK ? buf : "?", expected);
    }
}

static void check_shape(const char *in, const char *expected)
{
    char buf[4096];
    size_t len = 0;
    int st = ta_shape(NULL, in, buf, sizeof buf, &len);
    checks++;
    if (st != TA_OK || len != strlen(expected) ||
        memcmp(buf, expected, len) != 0) {
        failures++;
        printf("FAIL shape: st=%d len=%zu wantlen=%zu\n",
               st, len, strlen(expected));
    }
}

int main(void)
{
    /* ---- التطبيع ---- */
    check_norm("بِسْمِ ٱللَّهِ ٱلرَّحْمَٰنِ", TA_NORM_STRIP_DIACRITICS,
               "بسم ٱلله ٱلرحمن");
    check_norm("أإآٱ على مدرسة",
               TA_NORM_UNIFY_ALEF | TA_NORM_UNIFY_YEH | TA_NORM_UNIFY_TEH,
               "اااا علي مدرسه");
    check_norm("الســـلام", TA_NORM_STRIP_TATWEEL, "السلام");
    check_norm("١٢٣ ۴۵۶", TA_NORM_DIGITS_TO_ASCII, "123 456");
    check_norm("123", TA_NORM_DIGITS_TO_ARABIC, "١٢٣");
    check_norm("a\xE2\x80\x8D" "b\xE2\x80\x8C" "c\xE2\x80\x8F\xE2\x80\x8E"
               "\xD8\x9C", TA_NORM_STRIP_INVISIBLE, "abc");
    check_norm("\xEF\xBB\xBFسلام", TA_NORM_STRIP_INVISIBLE, "سلام");
    check_norm("  سلام   عليكم \n\t يا  ",
               TA_NORM_COLLAPSE_WS | TA_NORM_TRIM, "سلام عليكم يا");
    check_norm("  أ  ب ", TA_NORM_COLLAPSE_WS, " أ ب ");
    check_norm("  أ  ب  ", TA_NORM_TRIM, "أ  ب");
    check_norm("  أَحْمَدٌ ١٢٣  ",
               TA_NORM_STRIP_DIACRITICS | TA_NORM_UNIFY_ALEF |
               TA_NORM_DIGITS_TO_ASCII | TA_NORM_COLLAPSE_WS | TA_NORM_TRIM,
               "احمد 123");
    check_norm("سلام", 0, "سلام");

    /* كل تركيبات الأعلام تعمل */
    for (unsigned f = 0; f < 1024; f++) {
        char buf[256];
        size_t len;
        CHECK(ta_normalize(NULL, "  أَحْمَــدٌ ١٢٣ على مدرسة  ", f,
                           buf, sizeof buf, &len) == TA_OK);
    }

    /* عقد المخزن: قياس ثم سعة صغيرة ثم نجاح */
    {
        size_t need = 0, len = 0;
        CHECK(ta_normalize(NULL, "أحمد", TA_NORM_UNIFY_ALEF,
                           NULL, 0, &need) == TA_OK);
        CHECK(need == strlen("احمد"));
        char small[3];
        CHECK(ta_normalize(NULL, "أحمد", TA_NORM_UNIFY_ALEF,
                           small, sizeof small, &len) == TA_ERR_CAPACITY);
        CHECK(len == need);
        CHECK(ta_normalize(NULL, NULL, 0, small, sizeof small, &len)
              == TA_ERR_NULL);
    }

    /* UTF-8 غير صالح */
    {
        char buf[64];
        size_t len;
        CHECK(ta_normalize(NULL, "\xC3\x28", 0, buf, sizeof buf, &len)
              == TA_ERR_UTF8);
        CHECK(ta_normalize(NULL, "\xC0\x80", 0, buf, sizeof buf, &len)
              == TA_ERR_UTF8); /* مفرط */
        CHECK(ta_normalize(NULL, "\xED\xA0\x80", 0, buf, sizeof buf, &len)
              == TA_ERR_UTF8); /* بديل */
        CHECK(ta_normalize(NULL, "سلام\xD8", 0, buf, sizeof buf, &len)
              == TA_ERR_UTF8); /* مبتور */
    }

    /* ---- التشكيل ---- */
    {
        int has = -1;
        CHECK(ta_has_diacritics(NULL, "مُحَمَّد", &has) == TA_OK && has == 1);
        CHECK(ta_has_diacritics(NULL, "محمد", &has) == TA_OK && has == 0);
        size_t letters, marks, total;
        CHECK(ta_count(NULL, "بِسْم", &letters, &marks, &total) == TA_OK);
        CHECK(letters == 3 && marks == 2 && total == 5);
        CHECK(ta_count(NULL, "ab سلام 12", &letters, &marks, &total) == TA_OK);
        CHECK(letters == 6 && marks == 0 && total == 10);

        char buf[64];
        size_t len, map[64], map_len;
        CHECK(ta_strip_diacritics_map(NULL, "بِسْم", buf, sizeof buf, &len,
                                      map, 64, &map_len) == TA_OK);
        CHECK(strcmp(buf, "بسم") == 0 && len == 6 && map_len == 6);
        const size_t want_map[6] = {0, 0, 4, 4, 8, 8};
        CHECK(memcmp(map, want_map, sizeof want_map) == 0);
    }

    /* ---- التقطيع ---- */
    {
        const char *s = "سلام، عليكم! كيف حالك؟";
        ta_token tok[8];
        size_t count;
        CHECK(ta_tokenize_words(NULL, s, tok, 8, &count) == TA_OK);
        CHECK(count == 4);
        CHECK(tok[0].offset == 0 && tok[0].length == 8);
        CHECK(tok[1].offset == 11 && tok[1].length == 10);
        CHECK(tok[2].offset == 23 && tok[2].length == 6);
        CHECK(tok[3].offset == 30 && tok[3].length == 8);
        CHECK(memcmp(s + tok[1].offset, "عليكم", 10) == 0);

        const char *m = "hello سلام 123,world";
        CHECK(ta_tokenize_words(NULL, m, tok, 8, &count) == TA_OK);
        CHECK(count == 4);
        CHECK(tok[0].offset == 0 && tok[0].length == 5);
        CHECK(tok[1].offset == 6 && tok[1].length == 8);
        CHECK(tok[2].offset == 15 && tok[2].length == 3);
        CHECK(tok[3].offset == 19 && tok[3].length == 5);
        /* قياس وسعة */
        CHECK(ta_tokenize_words(NULL, m, NULL, 0, &count) == TA_OK && count == 4);
        CHECK(ta_tokenize_words(NULL, m, tok, 2, &count) == TA_ERR_CAPACITY);
        CHECK(count == 4);
    }
    {
        const char *s = "سلام. كيف حالك؟ أنا بخير! تمام";
        ta_token tok[8];
        size_t count;
        CHECK(ta_tokenize_sentences(NULL, s, tok, 8, &count) == TA_OK);
        CHECK(count == 4);
        CHECK(tok[0].offset == 0 && tok[0].length == 9);
        CHECK(tok[1].offset == 10 && tok[1].length == 17);
        CHECK(tok[2].offset == 28 && tok[2].length == 16);
        CHECK(tok[3].offset == 45 && tok[3].length == 8);
        CHECK(memcmp(s + tok[3].offset, "تمام", 8) == 0);

        const char *u = "سلام\xDB\x94 عليكم"; /* نقطة عربية كاملة U+06D4 */
        CHECK(ta_tokenize_sentences(NULL, u, tok, 8, &count) == TA_OK);
        CHECK(count == 2 && tok[0].length == 10);
    }

    /* ---- الربط والتشكيل ---- */
    {
        uint32_t forms[4];
        CHECK(ta_arabic_forms(NULL, 0x0628, forms) == TA_OK);
        CHECK(forms[0] == 0xFE8F && forms[1] == 0xFE91 &&
              forms[2] == 0xFE92 && forms[3] == 0xFE90);
        CHECK(ta_arabic_forms(NULL, 0x0627, forms) == TA_OK);
        CHECK(forms[0] == 0xFE8D && forms[3] == 0xFE8E);
        int jt;
        CHECK(ta_joining_type(NULL, 0x0627, &jt) == TA_OK && jt == TA_JOIN_RIGHT);
        CHECK(ta_joining_type(NULL, 0x0628, &jt) == TA_OK && jt == TA_JOIN_DUAL);
        CHECK(ta_joining_type(NULL, 0x0621, &jt) == TA_OK && jt == TA_JOIN_NONE);
        CHECK(ta_joining_type(NULL, 0x0631, &jt) == TA_OK && jt == TA_JOIN_RIGHT);
    }
    check_shape("لا", "\xEF\xBB\xBB");                       /* FEFB */
    check_shape("لآ", "\xEF\xBB\xB5");                       /* FEF5 */
    check_shape("لأ", "\xEF\xBB\xB7");                       /* FEF7 */
    check_shape("لإ", "\xEF\xBB\xB9");                       /* FEF9 */
    check_shape("سلام", "\xEF\xBA\xB3\xEF\xBB\xBC\xEF\xBB\xA1");
    check_shape("بسم", "\xEF\xBA\x91\xEF\xBA\xB4\xEF\xBB\xA2");
    check_shape("دار", "\xEF\xBA\xA9\xEF\xBA\x8D\xEF\xBA\xAD");
    check_shape("باب", "\xEF\xBA\x91\xEF\xBA\x8E\xEF\xBA\x8F");
    check_shape("بَسْم", "\xEF\xBA\x91\xD9\x8E\xEF\xBA\xB4\xD9\x92\xEF\xBB\xA2");
    check_shape("ب\xE2\x80\x8Cب", /* ZWNJ يقطع */
                "\xEF\xBA\x8F\xE2\x80\x8C\xEF\xBA\x8F");
    check_shape("ب\xE2\x80\x8Dب", /* ZWJ يفرض */
                "\xEF\xBA\x91\xE2\x80\x8D\xEF\xBA\x90");
    check_shape("abc 123", "abc 123");
    {
        char buf[64];
        size_t len, map[64], map_len;
        CHECK(ta_shape_map(NULL, "سلام", buf, sizeof buf, &len,
                           map, 64, &map_len) == TA_OK);
        CHECK(len == 9 && map_len == 9);
        const size_t want[9] = {0, 0, 0, 2, 2, 2, 6, 6, 6};
        CHECK(memcmp(map, want, sizeof want) == 0);
    }

    /* ---- المقارنة والبحث ---- */
    {
        int r;
        CHECK(ta_compare(NULL, "أحمد", "احمد", 0, &r) == TA_OK && r == 0);
        CHECK(ta_compare(NULL, "مُحَمَّدٌ", "محمد", 0, &r) == TA_OK && r == 0);
        CHECK(ta_compare(NULL, "على", "علي", 0, &r) == TA_OK && r == 0);
        CHECK(ta_compare(NULL, "مدرسة", "مدرسه", 0, &r) == TA_OK && r == 0);
        CHECK(ta_compare(NULL, "الســلام", "السلام", 0, &r) == TA_OK && r == 0);
        CHECK(ta_compare(NULL, "أحمد", "احمد", TA_CMP_STRICT_ALEF, &r) == TA_OK
              && r != 0);
        CHECK(ta_compare(NULL, "مُحمد", "محمد", TA_CMP_STRICT_ALL, &r) == TA_OK
              && r != 0);
        CHECK(ta_compare(NULL, "اب", "ات", 0, &r) == TA_OK && r == -1);
        CHECK(ta_compare(NULL, "ات", "اب", 0, &r) == TA_OK && r == 1);

        size_t off;
        CHECK(ta_search(NULL, "قال مُحَمَّدٌ سلام", "محمد", 0, &off) == TA_OK);
        CHECK(off == 7);
        CHECK(ta_search(NULL, "جاء أحمد اليوم", "احمد", 0, &off) == TA_OK);
        CHECK(off == 7);
        CHECK(ta_search(NULL, "الســلام عليكم", "السلام", 0, &off) == TA_OK);
        CHECK(off == 0);
        CHECK(ta_search(NULL, "سلام", "حرب", 0, &off) == TA_ERR_NOT_FOUND);
        CHECK(off == (size_t)-1);
        CHECK(ta_search(NULL, "سلام", "", 0, &off) == TA_OK && off == 0);
    }

    /* ---- الكشف ---- */
    {
        double ratio;
        CHECK(ta_arabic_ratio(NULL, "سلام", &ratio) == TA_OK && ratio == 1.0);
        CHECK(ta_arabic_ratio(NULL, "ab سلام", &ratio) == TA_OK);
        CHECK(ratio > 0.5714 && ratio < 0.5715);
        CHECK(ta_arabic_ratio(NULL, "", &ratio) == TA_OK && ratio == 0.0);
        int has;
        CHECK(ta_has_presentation_forms(NULL, "\xEF\xBB\xBB", &has) == TA_OK
              && has == 1);
        CHECK(ta_has_presentation_forms(NULL, "سلام", &has) == TA_OK && has == 0);
    }

    /* ---- نص ١٠٬٠٠٠ حرف ---- */
    {
        size_t reps = 2000; /* "سلام " = 5 حروف × 2000 = 10000 */
        char *big = malloc(reps * 9 + 1);
        char *out = malloc(reps * 9 + 1);
        CHECK(big != NULL && out != NULL);
        for (size_t k = 0; k < reps; k++) memcpy(big + k * 9, "سلام ", 9);
        big[reps * 9] = '\0';
        size_t letters, marks, total;
        CHECK(ta_count(NULL, big, &letters, &marks, &total) == TA_OK);
        CHECK(total == 10000 && letters == 8000 && marks == 0);
        size_t len;
        CHECK(ta_normalize(NULL, big, TA_NORM_COLLAPSE_WS | TA_NORM_TRIM,
                           out, reps * 9 + 1, &len) == TA_OK);
        CHECK(len == reps * 9 - 1);
        ta_token *tok = malloc(reps * sizeof *tok);
        size_t count;
        CHECK(ta_tokenize_words(NULL, big, tok, reps, &count) == TA_OK);
        CHECK(count == reps);
        CHECK(tok[reps - 1].offset == (reps - 1) * 9 && tok[reps - 1].length == 8);
        free(big);
        free(out);
        free(tok);
    }

    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
