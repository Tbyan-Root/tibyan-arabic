/* tibyan_arabic.h — مكتبة النص العربي (نواة C11 جاهزة للربط)
 *
 * مكتبة مستقلة لمعالجة النص العربي: تطبيع، تشكيل، تقطيع، ربط حروف للعرض،
 * مقارنة وبحث بالتكافؤ، وكشف. C11 صافية، بلا أي مكتبات خارجية، UTF-8 دخولًا
 * وخروجًا، بلا اعتماد على locale، وبلا حالة عامة قابلة للتعديل (آمنة للخيوط).
 *
 * عقد المخزن المؤقت (Buffer contract):
 * - كل دالة تُنتج مخرجات تكتب في مخزن يوفّره المستدعي مع سعته الصريحة،
 *   وتكتب الطول المطلوب بالبايت في *out_len (بدون بايت الإنهاء الصفري).
 * - للقياس أولًا: مرّر out = NULL وcap = 0، فتُرجع الدالة TA_OK ويكون
 *   *out_len هو الطول المطلوب؛ ثم خصّص required + 1 واستدعِ مرة ثانية.
 * - إن كانت السعة أصغر من المطلوب تُرجع TA_ERR_CAPACITY ويكون *out_len هو
 *   الطول المطلوب، ومحتوى المخزن غير مُعرَّف (قد يكون جزئيًا) لكن لا يحدث
 *   أي تجاوز للمخزن أبدًا.
 * - عند النجاح وبسعة أكبر من الطول، يُكتب بايت إنهاء صفري بعد المخرجات.
 * - المدخلات سلاسل UTF-8 منتهية بصفر؛ النصوص ذات الصفر المضمّن غير مدعومة.
 * - كل دالة تأخذ سياقًا صريحًا (ta_context) أول معامل؛ يجوز تمرير NULL،
 *   والسياق حاليًا بلا حالة (محجوز للتوسّع دون كسر الواجهة).
 *
 * أكواد الحالة:
 *   TA_OK            = 0  نجاح
 *   TA_ERR_NULL      = 1  معامل إلزامي NULL
 *   TA_ERR_UTF8      = 2  مدخل ليس UTF-8 صالحًا (مبتور/مفرط/بديل/خارج النطاق)
 *   TA_ERR_CAPACITY  = 3  سعة المخزن أصغر من المطلوب (انظر *out_len)
 *   TA_ERR_NOT_FOUND = 4  البحث لم يجد شيئًا (ta_search فقط)
 */
#ifndef TIBYAN_ARABIC_H
#define TIBYAN_ARABIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ta_context {
    int reserved; /* محجوز؛ لا حالة حاليًا */
} ta_context;

enum {
    TA_OK = 0,
    TA_ERR_NULL = 1,
    TA_ERR_UTF8 = 2,
    TA_ERR_CAPACITY = 3,
    TA_ERR_NOT_FOUND = 4
};

/* أعلام التطبيع — كل خطوة قابلة للتشغيل وحدها، وكل التركيبات تعمل.
 * عند اجتماع علمَي الأرقام معًا يسبق التحويل إلى ASCII. */
enum {
    TA_NORM_STRIP_DIACRITICS = 1u << 0, /* حذف التشكيل (فتحة/ضمة/كسرة/سكون/شدة/تنوين...) */
    TA_NORM_STRIP_TATWEEL    = 1u << 1, /* حذف التطويل U+0640 */
    TA_NORM_UNIFY_ALEF       = 1u << 2, /* أ إ آ ٱ ← ا */
    TA_NORM_UNIFY_YEH        = 1u << 3, /* ى ← ي */
    TA_NORM_UNIFY_TEH        = 1u << 4, /* ة ← ه */
    TA_NORM_DIGITS_TO_ASCII  = 1u << 5, /* ٠-٩ و۰-۹ ← 0-9 */
    TA_NORM_DIGITS_TO_ARABIC = 1u << 6, /* 0-9 ← ٠-٩ (عربية مشرقية) */
    TA_NORM_STRIP_INVISIBLE  = 1u << 7, /* حذف ZWJ/ZWNJ/RLM/LRM/ALM/BOM */
    TA_NORM_COLLAPSE_WS      = 1u << 8, /* ضغط متتاليات الفراغات إلى مسافة واحدة */
    TA_NORM_TRIM             = 1u << 9  /* قصّ الفراغات من الطرفين */
};

/* أعلام المقارنة/البحث: الافتراضي يتجاهل التشكيل والتطويل ومتغيرات
 * الألف والياء والتاء المربوطة؛ كل علم يجعل جانبًا صارمًا. */
enum {
    TA_CMP_STRICT_DIACRITICS = 1u << 0,
    TA_CMP_STRICT_TATWEEL    = 1u << 1,
    TA_CMP_STRICT_ALEF       = 1u << 2,
    TA_CMP_STRICT_YEH        = 1u << 3,
    TA_CMP_STRICT_TEH        = 1u << 4,
    TA_CMP_STRICT_ALL        = 0x1fu
};

/* نوع ربط الحرف: لا يربط أبدًا / يربط بما قبله فقط / يربط بالجهتين */
enum {
    TA_JOIN_NONE  = 0,
    TA_JOIN_RIGHT = 1, /* مثل ا د ر و: لا يتصل بالحرف التالي */
    TA_JOIN_DUAL  = 2
};

/* رمز مقطّع: إزاحة وطول بالبايت في النص الأصلي */
typedef struct ta_token {
    size_t offset;
    size_t length;
} ta_token;

/* ---- التطبيع ---- */
/* يطبّع in حسب الأعلام ويكتب الناتج في out. انظر عقد المخزن أعلاه. */
int ta_normalize(const ta_context *ctx, const char *in, unsigned flags,
                 char *out, size_t cap, size_t *out_len);

/* ---- التشكيل ---- */
/* هل يحتوي النص على أي علامة تشكيل؟ *out = 1 أو 0 */
int ta_has_diacritics(const ta_context *ctx, const char *in, int *out);
/* عدّ الحروف (عربية ولاتينية) وعلامات التشكيل ومجموع نقاط الترميز، منفصلة.
 * يجوز تمرير NULL لأي عدّاد لا تحتاجه. */
int ta_count(const ta_context *ctx, const char *in,
             size_t *letters, size_t *marks, size_t *codepoints);
/* حذف التشكيل مع خريطة فهارس: map[i] = إزاحة البايت في النص الأصلي لبداية
 * نقطة الترميز التي أنتجت البايت i في النص المحذوف تشكيله. عدد عناصر
 * الخريطة = *out_len. مرّر map = NULL للقياس؛ *map_len = العدد المطلوب. */
int ta_strip_diacritics_map(const ta_context *ctx, const char *in,
                            char *out, size_t cap, size_t *out_len,
                            size_t *map, size_t map_cap, size_t *map_len);

/* ---- التقطيع ---- */
/* تقطيع إلى كلمات على الفراغات وعلامات الترقيم العربية (، ؛ ؟ ٪ ٫ ٬ « »)
 * ومقابلاتها ASCII؛ لا يُقطع داخل كلمة أبدًا. الرموز لا تشمل الفواصل،
 * وكل رمز بإزاحته وطوله بالبايت في النص الأصلي.
 * مرّر tokens = NULL للقياس؛ *count = العدد المطلوب. */
int ta_tokenize_words(const ta_context *ctx, const char *in,
                      ta_token *tokens, size_t cap, size_t *count);
/* تقطيع إلى جمل على . ! ? ؟ والنقطة العربية الكاملة U+06D4؛ علامة الإنهاء
 * تبقى داخل رمز الجملة، والفراغات الطرفية خارج الرمز. */
int ta_tokenize_sentences(const ta_context *ctx, const char *in,
                          ta_token *tokens, size_t cap, size_t *count);

/* ---- الربط والتشكيل للعرض ---- */
/* الأشكال الأربعة (منعزل، أولي، وسطي، نهائي) لحرف U+0621..U+064A.
 * لغير الحروف العربية تُملأ الأشكال بنقطة الترميز نفسها. */
int ta_arabic_forms(const ta_context *ctx, uint32_t cp, uint32_t forms[4]);
/* نوع ربط نقطة ترميز: TA_JOIN_NONE / TA_JOIN_RIGHT / TA_JOIN_DUAL */
int ta_joining_type(const ta_context *ctx, uint32_t cp, int *out);
/* تحويل نص بترتيب منطقي إلى أشكال عرض (Presentation Forms) مع ربط صحيح
 * ولام-ألف لكل متغيرات الألف (منعزلة ونهائية). علامات التشكيل شفافة
 * للربط وتبقى بعد حرفها. ZWJ يفرض الربط وZWNJ يقطعه. غير العربي يمر كما هو. */
int ta_shape(const ta_context *ctx, const char *in,
             char *out, size_t cap, size_t *out_len);
/* مثل ta_shape مع خريطة: map[i] = إزاحة البايت في المدخل لبداية المقطع
 * (cluster) الذي أنتج البايت i؛ بايتات لام-ألف كلها تشير إلى اللام. */
int ta_shape_map(const ta_context *ctx, const char *in,
                 char *out, size_t cap, size_t *out_len,
                 size_t *map, size_t map_cap, size_t *map_len);

/* ---- المقارنة والبحث ---- */
/* مقارنة بالتكافؤ الافتراضي (تجاهل التشكيل/التطويل/المتغيرات) ما لم تُطلب
 * الصرامة بالأعلام. *result = -1 أو 0 أو 1 بترتيب نقاط الترميز المطبّعة. */
int ta_compare(const ta_context *ctx, const char *a, const char *b,
               unsigned flags, int *result);
/* بحث عن جزء بنفس التكافؤ؛ *offset = إزاحة البايت في النص الأصلي (haystack).
 * الإبرة الفارغة (أو كلها علامات متجاهَلة) توجد عند 0.
 * عدم الوجود: TA_ERR_NOT_FOUND و*offset = SIZE_MAX. */
int ta_search(const ta_context *ctx, const char *haystack, const char *needle,
              unsigned flags, size_t *offset);

/* ---- الكشف ---- */
/* نسبة الحروف العربية إلى مجموع نقاط الترميز (0 للنص الفارغ). */
int ta_arabic_ratio(const ta_context *ctx, const char *in, double *ratio);
/* هل يحتوي النص أشكال عرض عربية (FB50–FDFF / FE70–FEFF عدا BOM)؟
 * علامة شائعة على تشكيل مزدوج. *out = 1 أو 0 */
int ta_has_presentation_forms(const ta_context *ctx, const char *in, int *out);

#ifdef __cplusplus
}
#endif

#endif /* TIBYAN_ARABIC_H */
