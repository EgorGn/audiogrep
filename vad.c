#include "header/vad.h"
#include <math.h>
#include <stdlib.h>
#include "header/wav.h"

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

static double speech_threshold(double background_noise, double reserve) {
    const double min_threshold_dbfs = -60.0;
    const double threshold = background_noise + reserve;
    if (threshold < min_threshold_dbfs) {
        return min_threshold_dbfs;
    }
    return threshold;
}

int is_speech(double dBFS, double background_noise, double reserve) {
    if (dBFS == -INFINITY) {
        return 0;
    }
    if (dBFS >= speech_threshold(background_noise, reserve)) {
        return 1;
    } else {
        return 0;
    }
}

double calculate_background_noise(double *dBFS_values, size_t count_of_samples) {
    if (count_of_samples == 0) {
        return NAN;
    }
    int index_of_first_nonNull = -1;
    int index_of_last_nonNull = -1;
    for (size_t i = 0; i < count_of_samples; i++) {
        if (dBFS_values[i] != -INFINITY) {
            if (index_of_first_nonNull == -1) {
                index_of_first_nonNull = i;
            }
            index_of_last_nonNull = i;
        }
    }
    if (index_of_first_nonNull == -1 || index_of_last_nonNull == -1) {
        return -INFINITY;
    }
    double *dBFS_values_copy = malloc((index_of_last_nonNull - index_of_first_nonNull + 1) * sizeof(double));
    if (dBFS_values_copy == NULL) {
        return NAN;
    }
    for (size_t i = 0; i < index_of_last_nonNull - index_of_first_nonNull + 1; i++) {
        dBFS_values_copy[i] = dBFS_values[index_of_first_nonNull + i];
    }
    double res;
    qsort(dBFS_values_copy, index_of_last_nonNull - index_of_first_nonNull + 1, sizeof(double), compare_doubles);
    if ((index_of_last_nonNull - index_of_first_nonNull + 1) % 5 == 0) {
        res = dBFS_values_copy[(index_of_last_nonNull - index_of_first_nonNull + 1) / 5 - 1];
    } else {
        res = dBFS_values_copy[(index_of_last_nonNull - index_of_first_nonNull + 1) / 5];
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
size_t count_frame(size_t sample_count)
{
    int count_frame;

    if (sample_count % FRAME_SAMPLES == 0) {
        count_frame = sample_count / FRAME_SAMPLES;
    } else {
        count_frame = sample_count / FRAME_SAMPLES + 1;
    }
    return count_frame;   
}
size_t frame_analyze(int16_t *samples, size_t sample_count, struct Frame *frames) {
    if (sample_count == 0 || frames == NULL) {
        return 0;
    }
    size_t actual_frame_count = 0;
    size_t max_frames;

    max_frames = count_frame(sample_count);
    for (size_t i = 0; actual_frame_count < max_frames; i++) {
        size_t start_i = i * FRAME_SAMPLES;
        size_t end_i = (i + 1) * FRAME_SAMPLES;
        if (end_i > sample_count) {
            end_i = sample_count;
        }
        size_t current_frame_size = end_i - start_i;

        frames[actual_frame_count].RMS = calculate_rms(&samples[start_i], current_frame_size);
        frames[actual_frame_count].dBFS = rms_to_dbfs(frames[actual_frame_count].RMS);
        frames[actual_frame_count].ZCR = calculate_zcr(&samples[start_i], current_frame_size);

        actual_frame_count++;
    }

    return actual_frame_count;
}

int classify_frame(const struct Frame *frame, size_t frame_count, double reserve, int *speech_flags) {
    if (frame == NULL || speech_flags == NULL || frame_count == 0) {
        return -1;
    }
    
    double *dBFS_values = malloc(frame_count * sizeof(double));
    if (dBFS_values == NULL) {
        return -1;
    }

    for (size_t i = 0; i < frame_count; i++) {
        dBFS_values[i] = frame[i].dBFS;
    }

    double background_noise = calculate_background_noise(dBFS_values, frame_count);
    free(dBFS_values);
    if (isnan(background_noise)) {
        return -1;
    }
    int *second_circle_flags = malloc(frame_count * sizeof(int));
    if (second_circle_flags == NULL) {
        return -1;
    }
    for (size_t i = 0; i < frame_count; i++) {
        speech_flags[i] = is_speech(frame[i].dBFS, background_noise, reserve);
    }
    for (size_t i = 0; i < frame_count; i++) {
        int is_speech_neighbour = 0;
        if (speech_flags[i] == 1) {
            second_circle_flags[i] = 1;
            continue;
        }
        if (i > 0 && speech_flags[i - 1] == 1) {
            is_speech_neighbour = 1;
        }
        if (i < frame_count - 1 && speech_flags[i + 1] == 1) {
            is_speech_neighbour = 1;
        }
        second_circle_flags[i] = is_weak_speech(&frame[i], background_noise, reserve, 0.23, is_speech_neighbour);
    }
    for (size_t i = 0; i < frame_count; i++) {
        speech_flags[i] = second_circle_flags[i];
    }
    free(second_circle_flags);
    return 0;
}

int is_weak_speech(const struct Frame *frame, double background_noise, double reserve, double min_zcr, int is_speech_neighbour) {
    if (frame == NULL) {
        return 0;
    }
    if (is_speech_neighbour == 0) {
        return 0;
    }
    const double threshold = speech_threshold(background_noise, reserve);
    if (frame->ZCR >= min_zcr && frame->dBFS + 3 >= threshold && frame->dBFS < threshold) {
        return 1;
    } else {
        return 0;
    }
}