#include "header/wav.h"

static uint32_t read_uint32(const unsigned char *buff)
{
    return (uint32_t)buff[0] + (uint32_t)buff[1] * 256 +
           (uint32_t)buff[2] * 256 * 256 + (uint32_t)buff[3] * 256 * 256 * 256;
}

static int read_audio(FILE *file, struct WavAudio *audio)
{
    unsigned char header[12];
    unsigned char buff[8];
    unsigned char buff_fmt[40];
    int flag_fmt = 0;
    int audio_code = 0;
    int audio_channels = 0;
    uint32_t audio_hz = 0;
    int bps = 0;

    if(fseek(file, 0, SEEK_END) != 0)
        return WAV_IO_ERROR;
    long file_size = ftell(file);
    if(file_size < 0 || fseek(file, 0, SEEK_SET) != 0)
        return WAV_IO_ERROR;

    if(fread(header, 1, sizeof(header), file) != sizeof(header))
        return ferror(file) ? WAV_IO_ERROR : WAV_INVALID_FILE;
    if(memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0)
        return WAV_INVALID_FILE;

    uint32_t riff_size = read_uint32(header + 4);
    if(riff_size < 4 || (uint64_t)riff_size + 8 > (uint64_t)file_size)
        return WAV_INVALID_FILE;
    printf("RIFF: %.4s\n", header);
    printf("Size RIFF: %u\n", (unsigned)riff_size);
    printf("WAVE: %.4s\n", header + 8);

    size_t remaining = riff_size - 4;
    while(remaining > 0)
    {
        if(remaining < sizeof(buff))
            return WAV_INVALID_FILE;
        if(fread(buff, 1, sizeof(buff), file) != sizeof(buff))
            return ferror(file) ? WAV_IO_ERROR : WAV_INVALID_FILE;
        remaining -= sizeof(buff);
        size_t block_size = read_uint32(buff + 4);
        size_t padding = block_size % 2;
        if(block_size > remaining || padding > remaining - block_size)
            return WAV_INVALID_FILE;
        remaining -= block_size + padding;

        if(memcmp(buff, "fmt ", 4) == 0)
        {
            if(flag_fmt || block_size < 16)
                return WAV_INVALID_FILE;
            size_t size_fmt = block_size;
            if(size_fmt > sizeof(buff_fmt))
                size_fmt = sizeof(buff_fmt);
            if(fread(buff_fmt, 1, size_fmt, file) != size_fmt)
                return ferror(file) ? WAV_IO_ERROR : WAV_INVALID_FILE;
            audio_code = buff_fmt[0] + 256 * buff_fmt[1];
            audio_channels = buff_fmt[2] + 256 * buff_fmt[3];
            audio_hz = read_uint32(buff_fmt + 4);
            bps = buff_fmt[14] + 256 * buff_fmt[15];
            if(audio_code != DEFAULT_FMT && audio_code != EXTENDED_FMT)
                return WAV_UNSUPPORTED_FORMAT;
            if(audio_channels != CHANNEL_COUNT || audio_hz != SAMPLE_RATE_HZ || bps != BITS_PER_SAMPLE)
                return WAV_UNSUPPORTED_FORMAT;
            if(read_uint32(buff_fmt + 8) != SAMPLE_RATE_HZ * BYTE_PER_SAMPLE ||
               buff_fmt[12] + 256 * buff_fmt[13] != BYTE_PER_SAMPLE)
                return WAV_INVALID_FILE;
            if(audio_code == EXTENDED_FMT)
            {
                if(size_fmt < 40)
                    return WAV_INVALID_FILE;
                size_t extra_size = buff_fmt[16] + 256 * buff_fmt[17];
                if(extra_size < 22 || extra_size > block_size - 18)
                    return WAV_INVALID_FILE;
                if(memcmp(buff_fmt + 24, pcm_guid, 16) != 0)
                    return WAV_UNSUPPORTED_FORMAT;
            }
            flag_fmt = 1;
            block_size -= size_fmt;
        }
        else if(memcmp(buff, "data", 4) == 0)
        {
            if(!flag_fmt || audio->samples != NULL || block_size == 0 || block_size % BYTE_PER_SAMPLE != 0)
                return WAV_INVALID_FILE;
            audio->sample_count = block_size / BYTE_PER_SAMPLE;
            audio->samples = malloc(audio->sample_count * sizeof(*audio->samples));
            if(audio->samples == NULL)
                return WAV_OUT_OF_MEMORY;
            unsigned char buff_sample[2];
            for(size_t i = 0; i < audio->sample_count; i++)
            {
                if(fread(buff_sample, 1, 2, file) != 2)
                    return ferror(file) ? WAV_IO_ERROR : WAV_INVALID_FILE;
                int32_t val = buff_sample[0] + buff_sample[1] * 256;
                if(val >= 32768)
                    val -= 65536;
                audio->samples[i] = val;
            }
            continue;
        }
        if(block_size + padding > 0 && fseek(file, (long)(block_size + padding), SEEK_CUR) != 0)
            return WAV_IO_ERROR;
    }
    if(audio->samples == NULL)
        return WAV_INVALID_FILE;
    printf("Audio code: %d\n", audio_code);
    printf("Audio channels: %d\n", audio_channels);
    printf("Audio HZ: %u\n", (unsigned)audio_hz);
    printf("Bits per sample: %d\n", bps);
    return WAV_OK;
}

struct WavResult wav_read(const char *path, struct WavAudio *audio)
{
    struct WavResult res = {WAV_IO_ERROR};
    if(path == NULL || audio == NULL)
        return res;
    FILE *file = fopen(path, "rb");
    if(file == NULL)
        return res;
    struct WavAudio data = {0};
    res.code = read_audio(file, &data);
    if(fclose(file) != 0 && res.code == WAV_OK)
        res.code = WAV_IO_ERROR;
    if(res.code == WAV_OK)
        *audio = data;
    else
        wav_free(&data);
    return res;
}

struct WavResult wav_write(const char *path, const int16_t *sample, const size_t size_sample)
{
    uint16_t pcm_code = DEFAULT_FMT;
    uint16_t channel = MONO_CHANNEL;
    uint32_t hz = SAMPLE_RATE_HZ;
    uint32_t byte_rate = SAMPLE_RATE_HZ * BYTE_PER_SAMPLE;
    uint16_t byte_per_frame = BYTE_PER_SAMPLE;
    uint16_t bps = BITS_PER_SAMPLE;
    uint32_t fmt_size = 16;
    struct WavResult res = {WAV_IO_ERROR};
    if(path == NULL)
        return res;
    if(sample == NULL || size_sample == 0 || size_sample > (UINT32_MAX - 36) / BYTE_PER_SAMPLE)
    {
        res.code = WAV_INVALID_FILE;
        return res;
    }
    FILE *file = fopen(path, "wb");
    if(file == NULL)
        return res;
    uint32_t data_size = size_sample * BYTE_PER_SAMPLE;
    uint32_t riff_size = data_size + 36;
    if(fwrite("RIFF", 1, 4, file) == 4 &&
       fwrite(&riff_size, 4, 1, file) == 1 &&
       fwrite("WAVE", 1, 4, file) == 4 &&
       fwrite("fmt ", 1, 4, file) == 4 &&
       fwrite(&fmt_size, 4, 1, file) == 1 &&
       fwrite(&pcm_code, 2, 1, file) == 1 &&
       fwrite(&channel, 2, 1, file) == 1 &&
       fwrite(&hz, 4, 1, file) == 1 &&
       fwrite(&byte_rate, 4, 1, file) == 1 &&
       fwrite(&byte_per_frame, 2, 1, file) == 1 &&
       fwrite(&bps, 2, 1, file) == 1 &&
       fwrite("data", 1, 4, file) == 4 &&
       fwrite(&data_size, 4, 1, file) == 1 &&
       fwrite(sample, BYTE_PER_SAMPLE, size_sample, file) == size_sample)
        res.code = WAV_OK;
    if(fclose(file) != 0)
        res.code = WAV_IO_ERROR;
    return res;
}

void wav_free(struct WavAudio *audio)
{
    if(audio == NULL)
        return;
    free(audio->samples);
    audio->samples = NULL;
    audio->sample_count = 0;
}
