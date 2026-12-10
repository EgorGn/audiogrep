    #include "audiogrep.h"

struct WavResult wav_read(const char *path, struct WavAudio *audio)
{
    struct WavResult res;
    int riff_size;
    int size_head = 12;
    int flag_fmt = 0;
    int min_fmt_size = 16;
    int extended_fmt_size = 40;
    int size_fmt;
    int fmt_size;
    int audio_code; 
    int audio_channels;
    int audio_hz;
    int bps;
    if(path == NULL)
    {   
        res.code = WAV_IO_ERROR;
        return res;
    }
    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        res.code = WAV_IO_ERROR;
        return res;
    }
    unsigned char header[size_head];
    int header_size = fread(header, 1, size_head, file);
    if (header_size != size_head)
    {
        res.code = WAV_INVALID_FILE;
        fclose(file);
        return res;
    }
    else
    {
        if(header[0] != 'R' || header[1] != 'I' || header[2] != 'F' || header[3] != 'F')
        {
            res.code = WAV_INVALID_FILE;
            fclose(file);
            return res;
        }
        if(header[8] != 'W' || header[9] != 'A' || header[10] != 'V' || header[11] != 'E')
        {
            res.code = WAV_INVALID_FILE;
            fclose(file);
            return res;
        }
        riff_size = (uint32_t)header[4] + (uint32_t)header[5] * 256 + (uint32_t)header[6] * 256 * 256 + (uint32_t)header[7] * 256 * 256 * 256;
        printf("RIFF: %.4s\n", header);
        printf("Size RIFF: %zu\n", riff_size);
        printf("WAVE: %.4s\n", header + 8);
        unsigned char buff[8];
        while(fread(buff, 1, 8, file) == 8)
        {
            if(buff[0] == 'f' && buff[1] == 'm' && buff[2] == 't' && buff[3] == ' ')
            {
                flag_fmt = 1;
                fmt_size = (uint32_t)buff[4] + (uint32_t)buff[5] * 256 + (uint32_t)buff[6] * 256 * 256 + (uint32_t)buff[7] * 256 * 256 * 256;
                if(fmt_size < min_fmt_size)
                {
                    res.code = WAV_INVALID_FILE;
                    fclose(file);
                    return res;                
                }
                else
                {
                    unsigned char buff_fmt[fmt_size];
                    size_fmt = fread(buff_fmt, 1, fmt_size, file);
                    if(size_fmt < min_fmt_size || fmt_size != size_fmt)
                    {
                        res.code = WAV_INVALID_FILE;
                        fclose(file);
                        return res;                
                    }
                    else
                    {
                        audio_code = buff_fmt[0] + 256 * buff_fmt[1]; 
                        audio_channels = buff_fmt[2] + 256 * buff_fmt[3];
                        audio_hz = (uint32_t)buff_fmt[4] + 256 * (uint32_t)buff_fmt[5] + (uint32_t)buff_fmt[6] * 256 * 256 + (uint32_t)buff_fmt[7] * 256 * 256 * 256;
                        bps = buff_fmt[14] + 256 * buff_fmt[15];
                        if(audio_code != DEFAULT_FMT &&  audio_code != EXTENDED_FMT)
                        {
                            res.code = WAV_UNSUPPORTED_FORMAT;
                            fclose(file);
                            return res;            
                        }
                        if(audio_channels != CHANNEL_COUNT)
                        {
                            res.code = WAV_UNSUPPORTED_FORMAT;
                            fclose(file);
                            return res;            
                        }
                        if(audio_hz != SAMPLE_RATE_HZ)
                        {
                            res.code = WAV_UNSUPPORTED_FORMAT;
                            fclose(file);
                            return res;            
                        }
                        if(bps != BITS_PER_SAMPLE)
                        {
                            res.code = WAV_UNSUPPORTED_FORMAT;
                            fclose(file);
                            return res;   
                        }
                        if(audio_code == EXTENDED_FMT)
                        {
                            if(size_fmt < extended_fmt_size)
                            {
                                res.code = WAV_INVALID_FILE;
                                fclose(file);
                                return res;      
                            }
                            int is_pcm = memcmp(buff_fmt + 24, pcm_guid, 16) == 0;
                            if(!is_pcm)
                            {
                                res.code = WAV_UNSUPPORTED_FORMAT;
                                fclose(file);
                                return res;    
                            }
                        } 
                    }

                }
            }
            else
            {
                if(buff[0] == 'd' && buff[1] == 'a' && buff[2] == 't' && buff[3] == 'a' && flag_fmt == 1)
                {
                    int i;
                    int data_size = (uint32_t)buff[4] + (uint32_t)buff[5] * 256 + (uint32_t)buff[6] * 256 * 256 + (uint32_t)buff[7] * 256 * 256 * 256;
                    if(data_size % 2 != 0)
                    {
                        res.code = WAV_INVALID_FILE;
                        fclose(file);
                        return res; 
                    }
                    int sample_count = data_size / 2;
                    int16_t *samples = malloc(sample_count * sizeof *samples);
                    if(samples == NULL)
                    {
                        res.code = WAV_OUT_OF_MEMORY;
                        fclose(file);
                        free(samples);
                        return res;  
                    }
                    unsigned char buff_sample[2];
                    for(i = 0; i < sample_count; i++)
                    {
                        if(fread(buff_sample, 1, 2, file) != 2)
                        {
                            res.code = WAV_INVALID_FILE;
                            fclose(file);
                            free(samples);
                            return res;                              
                        }
                        int32_t val = buff_sample[0] + buff_sample[1] * 256;
                        if (val >= 32768) {
                            val -= 65536;
                        }
                        samples[i] = val;
                    }
                    audio->samples = samples;
                    audio->sample_count = sample_count;
                }
                else
                {
                    int block_size = (uint32_t)buff[4] + (uint32_t)buff[5] * 256 + (uint32_t)buff[6] * 256 * 256 + (uint32_t)buff[7] * 256 * 256 * 256;
                    unsigned char block_buff[block_size];
                    if(fread(block_buff, 1, block_size, file) != block_size)
                    {
                        res.code = WAV_INVALID_FILE;
                        fclose(file);
                        return res;  
                    }
                }
            }
        }
        printf("Audio code: %d\n", audio_code);
        printf("Auido channels: %d\n", audio_channels);
        printf("Auido HZ: %d\n", audio_hz);
        printf("Bits per sample: %d\n", bps);
        res.code = WAV_OK;
        fclose(file);
        return res;
    }
}

struct WavResult wav_write(const char *path, const uint16_t *sample, const size_t size_sample)
{
    int i;
    uint16_t pcm_code = DEFAULT_FMT;
    uint16_t channel = MONO_CHANNEL;
    uint32_t hz = SAMPLE_RATE_HZ;
    uint32_t byte_rate = SAMPLE_RATE_HZ * BYTE_PER_SAMPLE;
    uint16_t byte_per_frame = BYTE_PER_SAMPLE;
    uint32_t bps = BITS_PER_SAMPLE;

    uint32_t data_size;
    uint32_t riff_size;
    uint32_t fmt_size = 16;
    struct WavResult res;
    if(path == NULL)
    {   
        res.code = WAV_IO_ERROR;
        return res;
    }
    FILE *file = fopen(path, "wb");
    if (file == NULL)
    {
        res.code = WAV_IO_ERROR;
        return res;
    }
    data_size = size_sample * 2;
    riff_size = data_size + 4 + 8 + fmt_size + 8;
    fwrite("RIFF", 1, 4, file); 
    fwrite(&riff_size, 4, 1, file);
    fwrite("WAVE", 1, 4, file);
    fwrite("fmt ", 1, 4, file);
    fwrite(&fmt_size, 1, 4, file);
    fwrite(&pcm_code, 1, 2, file);
    fwrite(&channel, 1, 2, file);
    fwrite(&hz, 1, 4, file);
    fwrite(&byte_rate, 1, 4, file);
    fwrite(&byte_per_frame, 1, 2, file);
    fwrite(&bps, 1, 2, file);
    fwrite("data", 1, 4, file);
    fwrite(&data_size, 1, 4, file);
    size_t size_write = fwrite(sample, 2, size_sample, file);
    if(size_write != size_sample)
    {
        res.code = WAV_IO_ERROR;
        fclose(file);
        return res;
    }
    res.code = WAV_OK;
    fclose(file);
    return res;
}
void wav_free(struct WavAudio *audio)
{
    free(audio->samples);
    audio->samples = NULL;
    audio->sample_count = 0;
}