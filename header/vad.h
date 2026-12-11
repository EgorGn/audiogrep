#ifndef VAD_H
#define VAD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct Frame {
    double RMS;
    double dBFS;
    double ZCR;
};
struct SpeechInterval {
    int start;
    int end;
};
size_t count_frame(size_t sample_count);
size_t frame_analyze(int16_t *samples, size_t sample_count, struct Frame *frames);  

double calculate_rms(int16_t *samples, size_t sample_count);

double rms_to_dbfs(double rms);

int is_speech(double dBFS, double background_noise, double reserve);

int is_weak_speech(const struct Frame *frame, double background_noise, double reserve, double min_zcr, int is_speech_neighbour);

double calculate_background_noise(double *dBFS_values, size_t count_of_samples);

double calculate_zcr(int16_t *samples, size_t sample_count);

int classify_frame(const struct Frame *frame, size_t frame_count, double reserve, int *speech_flags);

#endif
