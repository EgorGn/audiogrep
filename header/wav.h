#ifndef AUDIOGREP_H
#define AUDIOGREP_H

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define DEFAULT_FMT 1
#define MONO_CHANNEL 1
#define EXTENDED_FMT 65534
#define SAMPLE_RATE_HZ 16000
#define CHANNEL_COUNT 1
#define BITS_PER_SAMPLE 16
#define BYTE_PER_SAMPLE (BITS_PER_SAMPLE / 8 * MONO_CHANNEL)
#define FRAME_DURATION_MS 25
#define FRAME_SAMPLES (SAMPLE_RATE_HZ * FRAME_DURATION_MS / 1000)

static const size_t max_pause_ms = 1000;
static const size_t max_pause_samples = max_pause_ms * SAMPLE_RATE_HZ / 1000;


static const unsigned char pcm_guid[16] = {
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71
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

struct WavResult wav_read(const char *path, struct WavAudio *audio);
struct WavResult wav_write(const char *path, const int16_t *sample, const size_t size_sample);
void wav_free(struct WavAudio *audio);
int procces_audio(struct WavAudio test_audio, struct WavResult test_read);


#endif
