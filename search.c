#include "search.h"

#include <stdint.h>
#include <stdlib.h>

/* KMP-ийн DFA (Sedgewick & Wayne, §5.3).
 * X нь pattern[1..j-1]-ийг уншсаны дараах restart төлөв. j төлөвийн
 * шилжилтүүдийг X төлөвөөс хуулж, зөвхөн тааралтын шилжилтийг j+1 болгоно.
 * Хугацаа O(256*m).
 */
void kmp_build_dfa(const unsigned char *pattern, size_t m, size_t *dfa,
                   size_t *restart)
{
    for (size_t c = 0; c < KMP_ALPHABET; ++c)
        dfa[c * m + 0] = 0;
    dfa[(size_t)pattern[0] * m + 0] = 1;

    size_t x = 0;
    for (size_t j = 1; j < m; ++j) {
        for (size_t c = 0; c < KMP_ALPHABET; ++c)
            dfa[c * m + j] = dfa[c * m + x];          /* mismatch: X-ээс хуулна */
        dfa[(size_t)pattern[j] * m + j] = j + 1;      /* match: дараагийн төлөв */
        x = dfa[(size_t)pattern[j] * m + x];          /* restart төлөвийг шинэчилнэ */
    }
    /* Давталтын төгсгөлд x нь pattern[1..m-1]-ийг уншсан төлөв буюу
     * бүтэн pattern-ийн хамгийн урт proper border-ийн урт. */
    *restart = x;
}

/* DFA-аар текстийг зүүнээс баруун тийш нэг удаа уншина.
 * Бэлтгэл + хайлт O(256*m+n), нэмэлт санах ой O(256*m).
 */
int search_all(const unsigned char *text, size_t n,
               const unsigned char *pattern, size_t m,
               match_fn emit, void *context)
{
    if (m == 0 || pattern == NULL || emit == NULL || (n > 0 && text == NULL))
        return SEARCH_BAD_ARGUMENT;
    if (m > n)
        return SEARCH_OK;

    /* 256 * m * sizeof(size_t) халихгүй эсэхийг шалгана. */
    if (m > SIZE_MAX / KMP_ALPHABET / sizeof(size_t))
        return SEARCH_NO_MEMORY;
    size_t *dfa = malloc((size_t)KMP_ALPHABET * m * sizeof(*dfa));
    if (dfa == NULL)
        return SEARCH_NO_MEMORY;

    size_t restart = 0;
    kmp_build_dfa(pattern, m, dfa, &restart);

    int status = SEARCH_OK;
    size_t state = 0;
    for (size_t i = 0; i < n; ++i) {
        state = dfa[(size_t)text[i] * m + state];
        if (state == m) {
            if (emit(i + 1 - m, context) != 0) {
                status = SEARCH_OUTPUT_ERROR;
                break;
            }
            state = restart;   /* давхцсан олдцыг алдахгүй */
        }
    }

    free(dfa);
    return status;
}
