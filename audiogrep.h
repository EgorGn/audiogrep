#ifndef AUDIOGREP_H
#define AUDIOGREP_H

#include <stddef.h>
#include <stdint.h>

enum {
    SAMPLE_RATE_HZ = 16000,
    CHANNEL_COUNT = 1,
    BITS_PER_SAMPLE = 16,
    FRAME_DURATION_MS = 25,
    FRAME_SAMPLES = SAMPLE_RATE_HZ * FRAME_DURATION_MS / 1000
};

struct WavAudio {
    int16_t *samples;
    size_t sample_count;
};

struct WavResult {
    int code;
};

#define WAV_OK 0
#define WAV_IO_ERROR 1
#define WAV_INVALID_FILE 2
#define WAV_UNSUPPORTED_FORMAT 3
#define WAV_OUT_OF_MEMORY 4

WavResult wav_read(const char *path, WavAudio *audio);

WavResult wav_write(const char *path, const int16_t *samples, size_t sample_count);

void wav_free(WavAudio *audio);

#endif
