#include "audiogrep.h"
void main()
{
    struct WavAudio test_audio;
    wav_read("testdata/speech-pauses.wav", &test_audio);
    printf("Samples: %zu\n", test_audio.sample_count);
    printf("Duration: %f\n", (double)test_audio.sample_count / SAMPLE_RATE_HZ);
}