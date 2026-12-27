#include <stdint.h>
/* noteQ = note length in quarter beats (bar=16 .. 1/16=1). Integer maths, no float drift. */
typedef struct { long long samples; int exact; double value; } result_t;
static result_t calc(int bpm10, int sr, int noteQ, int mult) {
    long long n = 150LL * sr * noteQ * mult;
    result_t r = { (2 * n + bpm10) / (2LL * bpm10), n % bpm10 == 0, (double)n / bpm10 };
    return r;
}
