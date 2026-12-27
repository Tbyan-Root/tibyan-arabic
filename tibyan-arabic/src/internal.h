/* internal.h — مساعدات داخلية مشتركة، ليست جزءًا من الواجهة العامة */
#ifndef TA_INTERNAL_H
#define TA_INTERNAL_H

#include "tibyan_arabic.h"

/* فكّ نقطة ترميز UTF-8 عند s (منتهية بصفر).
 * نجاح: TA_OK و*cp و*len (1..4). خطأ: TA_ERR_UTF8. */
int ta_utf8_decode(const char *s, uint32_t *cp, size_t *len);
/* ترميز نقطة ترميز في buf (4 بايتات على الأقل)؛ يُرجع عدد البايتات 1..4 */
size_t ta_utf8_encode(uint32_t cp, char *buf);
/* التحقق من صلاحية سلسلة كاملة */
int ta_utf8_validate(const char *s);

int ta_is_diacritic(uint32_t cp);
int ta_is_arabic_letter(uint32_t cp);
int ta_is_whitespace(uint32_t cp);
int ta_is_invisible(uint32_t cp);

/* كاتب مخرجات يحترم عقد المخزن: يعدّ دائمًا، ويكتب ما يتسع فقط */
typedef struct ta_writer {
    char *out;
    size_t cap;
    size_t len; /* الطول المطلوب الكلي */
} ta_writer;
void ta_writer_init(ta_writer *w, char *out, size_t cap);
void ta_writer_cp(ta_writer *w, uint32_t cp);
/* إنهاء: كتابة الصفر إن اتسع، و*out_len، وكود الحالة */
int ta_writer_finish(ta_writer *w, size_t *out_len);

#endif
