/* benchmark.c — قياس التطبيع والتقطيع على نص عربي بحجم 1 ميجا */
#define _POSIX_C_SOURCE 199309L
#include "../src/tibyan_arabic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

int main(void)
{
    const char *sentence =
        "قَالَ مُحَمَّدٌ: السَّلَامُ عَلَيْكُمْ، هٰذَا نَصٌّ عَرَبِيٌّ "
        "لِلْقِيَاسِ فِيهِ تَشْكِيلٌ وَأَرْقَامٌ ١٢٣ وَتَطْوِيلٌ ســلام. ";
    size_t slen = strlen(sentence);
    size_t target = 1024 * 1024;
    size_t reps = target / slen + 1;
    size_t total = reps * slen;
    char *text = malloc(total + 1);
    char *out = malloc(total + 1);
    ta_token *tokens = malloc(total * sizeof *tokens);
    if (!text || !out || !tokens) return 1;
    for (size_t k = 0; k < reps; k++) memcpy(text + k * slen, sentence, slen);
    text[total] = '\0';

    unsigned flags = TA_NORM_STRIP_DIACRITICS | TA_NORM_STRIP_TATWEEL |
                     TA_NORM_UNIFY_ALEF | TA_NORM_UNIFY_YEH | TA_NORM_UNIFY_TEH |
                     TA_NORM_DIGITS_TO_ASCII | TA_NORM_COLLAPSE_WS | TA_NORM_TRIM;

    const int iters = 20;
    size_t out_len = 0;
    double best = 1e30, sum = 0;
    for (int i = 0; i < iters; i++) {
        double t0 = now_ms();
        int st = ta_normalize(NULL, text, flags, out, total + 1, &out_len);
        double dt = now_ms() - t0;
        if (st != TA_OK) { printf("normalize failed %d\n", st); return 1; }
        if (dt < best) best = dt;
        sum += dt;
    }
    printf("normalize: %zu bytes -> %zu bytes, best %.2f ms, avg %.2f ms "
           "(%.0f MB/s best)\n",
           total, out_len, best, sum / iters,
           (double)total / (best / 1000.0) / 1e6);

    size_t count = 0;
    best = 1e30;
    sum = 0;
    for (int i = 0; i < iters; i++) {
        double t0 = now_ms();
        int st = ta_tokenize_words(NULL, text, tokens, total, &count);
        double dt = now_ms() - t0;
        if (st != TA_OK) { printf("tokenize failed %d\n", st); return 1; }
        if (dt < best) best = dt;
        sum += dt;
    }
    printf("tokenize:  %zu bytes -> %zu words, best %.2f ms, avg %.2f ms "
           "(%.0f MB/s best)\n",
           total, count, best, sum / iters,
           (double)total / (best / 1000.0) / 1e6);

    free(text);
    free(out);
    free(tokens);
    return 0;
}
