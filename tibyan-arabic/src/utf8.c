/* utf8.c — فكّ وترميز UTF-8 صارم، وكاتب المخرجات */
#include "internal.h"

int ta_utf8_decode(const char *s, uint32_t *cp, size_t *len)
{
    const unsigned char *u = (const unsigned char *)s;
    uint32_t c = u[0];
    if (c < 0x80u) {
        *cp = c;
        *len = 1;
        return TA_OK;
    }
    if (c < 0xC2u) return TA_ERR_UTF8; /* بايت تابع وحده أو ترميز مفرط */
    if (c < 0xE0u) {
        if ((u[1] & 0xC0u) != 0x80u) return TA_ERR_UTF8;
        *cp = ((c & 0x1Fu) << 6) | (u[1] & 0x3Fu);
        *len = 2;
        return TA_OK;
    }
    if (c < 0xF0u) {
        if ((u[1] & 0xC0u) != 0x80u || (u[2] & 0xC0u) != 0x80u)
            return TA_ERR_UTF8;
        uint32_t v = ((c & 0x0Fu) << 12) | ((uint32_t)(u[1] & 0x3Fu) << 6) |
                     (u[2] & 0x3Fu);
        if (v < 0x800u) return TA_ERR_UTF8;               /* مفرط */
        if (v >= 0xD800u && v <= 0xDFFFu) return TA_ERR_UTF8; /* بديل */
        *cp = v;
        *len = 3;
        return TA_OK;
    }
    if (c < 0xF5u) {
        if ((u[1] & 0xC0u) != 0x80u || (u[2] & 0xC0u) != 0x80u ||
            (u[3] & 0xC0u) != 0x80u)
            return TA_ERR_UTF8;
        uint32_t v = ((c & 0x07u) << 18) | ((uint32_t)(u[1] & 0x3Fu) << 12) |
                     ((uint32_t)(u[2] & 0x3Fu) << 6) | (u[3] & 0x3Fu);
        if (v < 0x10000u || v > 0x10FFFFu) return TA_ERR_UTF8;
        *cp = v;
        *len = 4;
        return TA_OK;
    }
    return TA_ERR_UTF8;
}

size_t ta_utf8_encode(uint32_t cp, char *buf)
{
    unsigned char *u = (unsigned char *)buf;
    if (cp < 0x80u) {
        u[0] = (unsigned char)cp;
        return 1;
    }
    if (cp < 0x800u) {
        u[0] = (unsigned char)(0xC0u | (cp >> 6));
        u[1] = (unsigned char)(0x80u | (cp & 0x3Fu));
        return 2;
    }
    if (cp < 0x10000u) {
        u[0] = (unsigned char)(0xE0u | (cp >> 12));
        u[1] = (unsigned char)(0x80u | ((cp >> 6) & 0x3Fu));
        u[2] = (unsigned char)(0x80u | (cp & 0x3Fu));
        return 3;
    }
    u[0] = (unsigned char)(0xF0u | (cp >> 18));
    u[1] = (unsigned char)(0x80u | ((cp >> 12) & 0x3Fu));
    u[2] = (unsigned char)(0x80u | ((cp >> 6) & 0x3Fu));
    u[3] = (unsigned char)(0x80u | (cp & 0x3Fu));
    return 4;
}

int ta_utf8_validate(const char *s)
{
    size_t i = 0;
    while (s[i] != '\0') {
        uint32_t cp;
        size_t len;
        int st = ta_utf8_decode(s + i, &cp, &len);
        if (st != TA_OK) return st;
        i += len;
    }
    return TA_OK;
}

void ta_writer_init(ta_writer *w, char *out, size_t cap)
{
    w->out = out;
    w->cap = out ? cap : 0;
    w->len = 0;
}

void ta_writer_cp(ta_writer *w, uint32_t cp)
{
    char buf[4];
    size_t n = ta_utf8_encode(cp, buf);
    if (w->out && w->len + n <= w->cap) {
        for (size_t i = 0; i < n; i++) w->out[w->len + i] = buf[i];
    }
    w->len += n;
}

int ta_writer_finish(ta_writer *w, size_t *out_len)
{
    if (out_len) *out_len = w->len;
    if (!w->out) return TA_OK; /* وضع القياس */
    if (w->cap < w->len) return TA_ERR_CAPACITY;
    if (w->cap > w->len) w->out[w->len] = '\0';
    return TA_OK;
}
