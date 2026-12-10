#include "audiogrep.h"
int main(void)
{
    struct WavResult test_write;
    uint16_t test_sample[] = {0, 1000, 500};
    size_t count_sample = 3;
    test_write = wav_write("testdata/test_wav_write", test_sample, count_sample);
    printf("Test write status: %d\n\n", test_write.code);
    if(test_write.code != 0)
        return 1;   
    struct WavAudio test_write_wav = {0};
    struct WavResult test_read = wav_read("testdata/test_wav_write", &test_write_wav);
    printf("Test read status: %d\n", test_read.code);
    if(test_read.code != 0)
        return 1;
    printf("Samples: %zu\n", test_write_wav.sample_count);
    printf("Duration: %f\n\n", (double)test_write_wav.sample_count / SAMPLE_RATE_HZ); 
    struct WavAudio test_audio;
    wav_read("testdata/speech-pauses.wav", &test_audio);
    printf("Samples: %zu\n", test_audio.sample_count);
    printf("Duration: %f\n", (double)test_audio.sample_count / SAMPLE_RATE_HZ);
    wav_free(&test_write_wav);
    wav_free(&test_audio);
}