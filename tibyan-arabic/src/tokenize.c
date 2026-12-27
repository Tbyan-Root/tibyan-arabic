/* tokenize.c — تقطيع كلمات وجمل بإزاحات بايت في النص الأصلي */
#include "internal.h"

static int is_word_delim(uint32_t cp)
{
    if (ta_is_whitespace(cp)) return 1;
    switch (cp) {
    /* ترقيم عربي */
    case 0x060C: /* ، */
    case 0x061B: /* ؛ */
    case 0x061F: /* ؟ */
    case 0x066A: /* ٪ */
    case 0x066B: /* ٫ */
    case 0x066C: /* ٬ */
    case 0x00AB: /* « */
    case 0x00BB: /* » */
    case 0x0614: /* ٔ علامة ترقيم */
    case 0x06D4: /* ۔ نقطة كاملة */
        return 1;
    default:
        break;
    }
    /* مقابلات ASCII وعلامات ترقيم شائعة */
    if (cp < 0x80u) {
        const char *punct = ",;?%.!:()[]{}\"'/\\|@#$^&*+=<>~`";
        for (const char *p = punct; *p; p++)
            if (cp == (uint32_t)(unsigned char)*p) return 1;
    }
    return 0;
}

static int is_sentence_end(uint32_t cp)
{
    return cp == '.' || cp == '!' || cp == '?' || cp == 0x061Fu ||
           cp == 0x06D4u;
}

static void push_token(ta_token *tokens, size_t cap, size_t *count,
                       size_t offset, size_t length)
{
    if (tokens && *count < cap) {
        tokens[*count].offset = offset;
        tokens[*count].length = length;
    }
    (*count)++;
}

int ta_tokenize_words(const ta_context *ctx, const char *in,
                      ta_token *tokens, size_t cap, size_t *count)
{
    (void)ctx;
    if (!in || !count) return TA_ERR_NULL;
    *count = 0;
    size_t i = 0, word_start = 0;
    int in_word = 0;
    while (in[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st;
        if (is_word_delim(cp)) {
            if (in_word) {
                push_token(tokens, cap, count, word_start, i - word_start);
                in_word = 0;
            }
        } else if (!in_word) {
            word_start = i;
            in_word = 1;
        }
        i += len;
    }
    if (in_word) push_token(tokens, cap, count, word_start, i - word_start);
    if (tokens && cap < *count) return TA_ERR_CAPACITY;
    return TA_OK;
}

int ta_tokenize_sentences(const ta_context *ctx, const char *in,
                          ta_token *tokens, size_t cap, size_t *count)
{
    (void)ctx;
    if (!in || !count) return TA_ERR_NULL;
    *count = 0;
    size_t i = 0, sent_start = 0, last_non_ws_end = 0;
    int in_sent = 0;
    while (in[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(in + i, &cp, &len);
        if (st != TA_OK) return st;
        if (!in_sent) {
            if (ta_is_whitespace(cp)) { i += len; continue; }
            sent_start = i;
            in_sent = 1;
        }
        if (!ta_is_whitespace(cp)) last_non_ws_end = i + len;
        i += len;
        if (is_sentence_end(cp)) {
            push_token(tokens, cap, count, sent_start, i - sent_start);
            in_sent = 0;
        }
    }
    if (in_sent)
        push_token(tokens, cap, count, sent_start, last_non_ws_end - sent_start);
    if (tokens && cap < *count) return TA_ERR_CAPACITY;
    return TA_OK;
}
