#include "vad.h"
#include <math.h>
#include <stdlib.h>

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

static int compare_doubles(const void *a, const void *b) {
    double first_number = *(const double *)a;
    double second_number = *(const double *)b;
    double diff = first_number - second_number;
    if (diff < 0) return -1;
    if (diff > 0) return 1;
    return 0;
}

int is_speech(double dBFS, double background_noise, double reserve) {
    if (dBFS == -INFINITY) {
        return 0;
    }
    if (dBFS >= (background_noise + reserve)) {
        return 1;
    } else {
        return 0;
    }
}

double calculate_background_noise(double *dBFS_values, size_t count_of_samples) {
    if (count_of_samples == 0) {
        return NAN;
    }
    double *dBFS_values_copy = malloc(count_of_samples * sizeof(double));
    if (dBFS_values_copy == NULL) {
        return NAN;
    }
    for (size_t i = 0; i < count_of_samples; i++) {
        dBFS_values_copy[i] = dBFS_values[i];
    }
    double res;
    qsort(dBFS_values_copy, count_of_samples, sizeof(double), compare_doubles);
    if (count_of_samples % 5 == 0) {
        res = dBFS_values_copy[count_of_samples / 5 - 1];
    } else {
        res = dBFS_values_copy[count_of_samples / 5];
    }
    free(dBFS_values_copy);
    return res;
}

double calculate_zcr(int16_t *samples, size_t sample_count) {
    if (sample_count < 2) {
        return 0.0;
    }
    int16_t last_non_zero_sample = 0;
    double res = 0.0;
    for (size_t i = 1; i < sample_count; i++) {
        if (samples[i - 1] != 0) {
            last_non_zero_sample = samples[i - 1];
        }
        if ((last_non_zero_sample) * (samples[i]) < 0) {
            res += 1.0;
        }
    }
    return res / (sample_count - 1);
}