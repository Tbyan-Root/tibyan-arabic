# مكتبة النص العربي — Tibyan Arabic Text Core

نواة C11 صافية لمعالجة النص العربي، جاهزة للربط كبدائية في لغة «تبيان» أو
الاستخدام من أي برنامج C: بلا مكتبات خارجية، UTF-8 دخولًا وخروجًا، بلا
اعتماد على locale، بلا حالة عامة (آمنة للخيوط)، وبلا تخصيص ذاكرة خفي —
كل المخرجات في مخازن يوفّرها المستدعي.

## البناء والاختبار والقياس

```sh
make        # libtibyan_arabic.a بصفر تحذيرات -Wall -Wextra -Werror
make test   # اختبارات ذهبية تحت ASan/UBSan
make bench  # تطبيع وتقطيع نص عربي 1 ميجا
```

## عقد المخزن المؤقت

كل دالة تُنتج مخرجات تكتب في مخزنك مع سعته، وتضع الطول المطلوب بالبايت
(دون الصفر المنتهي) في `*out_len`. مرّر `NULL` للقياس أولًا، ثم خصّص
`required + 1` واستدعِ ثانية. السعة الأصغر تُرجع `TA_ERR_CAPACITY` مع
الطول المطلوب، ولا يحدث تجاوز مخزن أبدًا. كل دالة تُرجع كود حالة:
`TA_OK=0`، `TA_ERR_NULL=1`، `TA_ERR_UTF8=2`، `TA_ERR_CAPACITY=3`،
`TA_ERR_NOT_FOUND=4` (البحث فقط). المدخلات سلاسل UTF-8 منتهية بصفر،
وكل دالة تأخذ سياقًا صريحًا يجوز أن يكون `NULL`.

## الدوال

| الدالة | ماذا تفعل |
|---|---|
| `ta_normalize` | تطبيع بأعلام: حذف التشكيل/التطويل/غير المرئي، توحيد الألف والياء والتاء المربوطة، تحويل الأرقام بالاتجاهين، ضغط الفراغات وقصّها |
| `ta_has_diacritics` | هل في النص تشكيل؟ |
| `ta_count` | عدّ الحروف والعلامات ونقاط الترميز منفصلة |
| `ta_strip_diacritics_map` | حذف التشكيل مع خريطة من كل بايت مخرج إلى إزاحته الأصلية |
| `ta_tokenize_words` | كلمات على الفراغات والترقيم العربي وASCII، بإزاحات بايت أصلية |
| `ta_tokenize_sentences` | جمل على `. ! ? ؟` والنقطة العربية الكاملة |
| `ta_arabic_forms` | الأشكال الأربعة (منعزل/أولي/وسطي/نهائي) لحرف U+0621..U+064A |
| `ta_joining_type` | نوع الربط: لا يربط / يربط بما قبله / يربط بالجهتين |
| `ta_shape` / `ta_shape_map` | تحويل الترتيب المنطقي إلى أشكال عرض مع لام-ألف، والثانية مع خريطة مقاطع |
| `ta_compare` | مقارنة تتجاهل التشكيل والتطويل والمتغيرات افتراضيًا («أحمد» = «احمد»)، وأعلام للصرامة |
| `ta_search` | بحث بنفس التكافؤ يُرجع إزاحة البايت في النص الأصلي |
| `ta_arabic_ratio` | نسبة الحروف العربية إلى مجموع نقاط الترميز |
| `ta_has_presentation_forms` | كشف أشكال العرض (علامة تشكيل مزدوج) |

## أعلام التطبيع

`TA_NORM_STRIP_DIACRITICS`، `TA_NORM_STRIP_TATWEEL`، `TA_NORM_UNIFY_ALEF`
(أ إ آ ٱ ← ا)، `TA_NORM_UNIFY_YEH` (ى ← ي)، `TA_NORM_UNIFY_TEH` (ة ← ه)،
`TA_NORM_DIGITS_TO_ASCII` (٠-٩ و۰-۹ ← 0-9)، `TA_NORM_DIGITS_TO_ARABIC`
(العكس)، `TA_NORM_STRIP_INVISIBLE` (ZWJ/ZWNJ/RLM/LRM/ALM/BOM)،
`TA_NORM_COLLAPSE_WS`، `TA_NORM_TRIM`. كل التركيبات تعمل؛ عند اجتماع
علمَي الأرقام يسبق التحويل إلى ASCII.

أعلام المقارنة/البحث: `TA_CMP_STRICT_DIACRITICS`، `TA_CMP_STRICT_TATWEEL`،
`TA_CMP_STRICT_ALEF`، `TA_CMP_STRICT_YEH`، `TA_CMP_STRICT_TEH`،
`TA_CMP_STRICT_ALL`.

## مثال جاهز للنسخ

```c
#include "src/tibyan_arabic.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *in = "قَالَ أَحْمَدٌ: السَّلَامُ ١٢٣";
    unsigned flags = TA_NORM_STRIP_DIACRITICS | TA_NORM_UNIFY_ALEF |
                     TA_NORM_DIGITS_TO_ASCII;
    size_t need = 0;
    if (ta_normalize(NULL, in, flags, NULL, 0, &need) != TA_OK) return 1;
    char *out = malloc(need + 1);
    size_t len = 0;
    if (ta_normalize(NULL, in, flags, out, need + 1, &len) != TA_OK) return 1;
    printf("%s\n", out); /* قال احمد: السلام 123 */
    free(out);
    return 0;
}
```

```sh
cc -std=c11 example.c -L. -ltibyan_arabic -o example && ./example
```

## حدود معروفة

- المدخلات منتهية بصفر؛ الصفر المضمّن غير مدعوم.
- التشكيل للعرض يغطي الحروف U+0621..U+064A ولام-ألف؛ الحروف الموسّعة
  (فارسية/أردية) تمر كما هي.
- البحث خطي بسيط O(n·m) في أسوأ حالة؛ مناسب للنصوص العادية.
