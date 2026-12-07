#include "vad.h"
#include <math.h>

double calculate_rms(int16_t *samples, size_t sample_count) {
    if (sample_count == 0) {
        return 0;
    }

    int64_t sum_squares = 0;
    for (size_t i = 0; i < sample_count; i++) {
        sum_squares += (int64_t)samples[i] * samples[i];
    }

    double mean_square = (double)sum_squares / sample_count;
    return (sqrt(mean_square));
}

double rms_to_dbfs(double rms) {
    if (rms < 0) {
        return NAN;
    }
    else if (rms == 0) {
        return -INFINITY;
    }

    return 20 * log10(rms / 32768.0);
}