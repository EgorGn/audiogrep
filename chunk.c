#include "header/wav.h"
#include "header/vad.h"
#include "header/config.h"

static int split_interval(struct SpeechInterval *intervals, size_t start, size_t end, size_t max_size_chunk_sample)
{
    if(start >= end)
        return 0;
    size_t size_interval = end - start;
    int count = size_interval / max_size_chunk_sample;
    if(size_interval % max_size_chunk_sample != 0)
        count++;

    size_t size_chunk = size_interval / count;
    int remainder = size_interval % count;
    for(int i = 0; i < count; i++)
    {
        intervals[i].start = start;
        start += size_chunk;
        if(i < remainder)
            start++;
        intervals[i].end = start;
    }
    return count;
}

int merge_interval(struct SpeechInterval *intervals, int j, const size_t max_pause_samples, const size_t max_size_chunk_sample)
{
    int i, k = 0;

    for(i = 1; i < j; i++)
    {
        size_t size_pause = intervals[i].start - intervals[k].end;
        size_t size_interval = intervals[i].end - intervals[k].start;
        if(size_pause < max_pause_samples && size_interval < max_size_chunk_sample)
        {
            intervals[k].end = intervals[i].end;
        }
        else
        {
            k++;
            intervals[k] = intervals[i];
        }
    }
    return k;
}

static void add_padding(struct SpeechInterval *intervals, int count, size_t sample_count, size_t max_size_chunk_sample)
{
    int i;
    const size_t padding_ms = PADDING_MS;
    const size_t padding_samples = padding_ms * SAMPLE_RATE_HZ / 1000;
    size_t half_pause = 0;

    for(i = 0; i < count; i++)
    {
        size_t before = intervals[i].start;
        size_t after = sample_count - intervals[i].end;

        if(i > 0)
            before = half_pause;
        if(i + 1 < count)
            after = (intervals[i + 1].start - intervals[i].end) / 2;
        half_pause = after;
        if(before > padding_samples)
            before = padding_samples;
        if(after > padding_samples)
            after = padding_samples;
        size_t free_samples = max_size_chunk_sample - (intervals[i].end - intervals[i].start);
        if(after > free_samples)
            after = free_samples;
        if(before > free_samples - after)
            before = free_samples - after;
        intervals[i].start -= before;
        intervals[i].end += after;
    }
}

int procces_audio(struct WavAudio test_audio, struct WavResult test_read)
{
    int result_error = test_read.code;
    if(result_error == 0)
    {
        struct WavResult res;
        int j = 0, k;
        size_t start = 0;
        int current_flag;  
        int count_chunks = 0;  
        double save_time = 0, duration = 0;  
        size_t size_interval;
        const size_t min_pause_ms = MIN_PAUSE_MS;
        const size_t min_size_chunk_ms = MIN_SIZE_CHUNK_MS;
        const size_t max_size_chunk_sec = MAX_SIZE_CHUNK_SEC;
        const size_t max_pause_samples = min_pause_ms * SAMPLE_RATE_HZ / 1000;
        const size_t min_size_chunk_sample = min_size_chunk_ms * SAMPLE_RATE_HZ / 1000;
        const size_t max_size_chunk_sample = max_size_chunk_sec * SAMPLE_RATE_HZ;
        double start_sec, end_sec;
        char path[64];
        if(test_audio.samples == NULL || test_audio.sample_count == 0 || max_size_chunk_sample == 0)
            return WAV_INVALID_FILE;
        size_t max_count_frame = count_frame(test_audio.sample_count);
        struct Frame *frame = malloc(sizeof(*frame) * max_count_frame);
        if(frame == NULL)
        {
            printf("Ошибка выделения памяти под фреймы\n");
            return WAV_OUT_OF_MEMORY;
        }
        size_t count_clear_frame = frame_analyze(test_audio.samples, test_audio.sample_count, frame);
        if(count_clear_frame == 0)
        {
            printf("Не удалось обработать фреймы\n");
            free(frame);
            return WAV_INVALID_FILE;
        }
        int *speech_flags = malloc(count_clear_frame * sizeof(*speech_flags));
        if(speech_flags == NULL)
        {
            printf("Ошибка выделения памяти под флаги речи\n");
            free(frame);
            return WAV_OUT_OF_MEMORY;
        }
        if(classify_frame(frame, count_clear_frame, RESERVE_DB, speech_flags))
        {
            printf("Ошибка вычисления уровня шума\n");
            free(frame);
            free(speech_flags);
            return WAV_OUT_OF_MEMORY;
        }
        free(frame);
        struct SpeechInterval *intervals = malloc(sizeof(*intervals) * count_clear_frame);
        if(intervals == NULL)
        {
            printf("Ошибка выделения памяти под интервалы речи\n");
            free(speech_flags);
            return WAV_OUT_OF_MEMORY;
        }
        current_flag = *speech_flags;

        for(size_t i = 1; i < count_clear_frame; i++)
        {
            if(current_flag != speech_flags[i])
            {
                if(speech_flags[i] == 0)
                    j += split_interval(&intervals[j], start, i * FRAME_SAMPLES, max_size_chunk_sample);
                start = i * FRAME_SAMPLES;
                current_flag = speech_flags[i];
            } 
        }
        free(speech_flags);
        if(current_flag == 1)
            j += split_interval(&intervals[j], start, test_audio.sample_count, max_size_chunk_sample);
        duration = (double)test_audio.sample_count / SAMPLE_RATE_HZ;
        printf("Количество обработанных фреймов: %zu\n", count_clear_frame);
        printf("Количество сэмплов: %zu\n", test_audio.sample_count);
        printf("Длительность: %f\n", duration);
        if(j > 0)
        {
            k = merge_interval(intervals, j, max_pause_samples, max_size_chunk_sample);
            add_padding(intervals, k + 1, test_audio.sample_count, max_size_chunk_sample);
            size_t total_samples = 0, merged_count = 0;
            int count_intervals = 0;
            for(int i = 0; i < k + 1; i++)
            {
                size_interval = intervals[i].end - intervals[i].start;
                if(size_interval < min_size_chunk_sample)
                    continue;
                intervals[count_intervals] = intervals[i];
                count_intervals++;
                total_samples += size_interval;
            }
            int16_t *merged = NULL;
            if(total_samples > 0)
            {
                merged = malloc(sizeof(*merged) * total_samples);
                if(merged == NULL)
                {
                    printf("Ошибка выделения памяти под общую запись\n");
                    free(intervals);
                    return WAV_OUT_OF_MEMORY;
                }
            }
            FILE *csv = fopen("outputdata/segments.csv", "w");
            if(csv == NULL)
            {
                printf("Не удалось создать csv файл\n");
                free(merged);
                free(intervals);
                return WAV_IO_ERROR;
            }
            if(fprintf(csv, "chunk_file|orig_start_sec|orig_end_sec|duration_sec\n") < 0)
                result_error = WAV_IO_ERROR;
            for(int i = 0; i < count_intervals && result_error == WAV_OK; i++)
            {
                snprintf(path, sizeof path, "outputdata/test_chunk%d.wav", i + 1);
                start_sec = (double)intervals[i].start / (double)SAMPLE_RATE_HZ;
                end_sec = (double)intervals[i].end / (double)SAMPLE_RATE_HZ;
                size_interval = intervals[i].end - intervals[i].start;
                res = wav_write(path, &test_audio.samples[intervals[i].start], size_interval);
                if(res.code != WAV_OK)
                {
                    printf("Не удалось записать %s\n", path);
                    result_error = res.code;
                    break;
                }
                if(fprintf(csv, "%s|%.3f|%.3f|%.3f\n", path, start_sec, end_sec, end_sec - start_sec) < 0)
                {
                    result_error = WAV_IO_ERROR;
                    break;
                }
                memcpy(&merged[merged_count], &test_audio.samples[intervals[i].start], size_interval * sizeof(*merged));
                merged_count += size_interval;
                save_time += end_sec - start_sec;
                count_chunks++;
            }
            if(fclose(csv) != 0)
                result_error = WAV_IO_ERROR;
            if(result_error == WAV_OK && merged_count > 0)
            {
                res = wav_write("outputdata/merged.wav", merged, merged_count);
                if(res.code != 0)
                {
                    printf("Не удалось записать merged.wav\n");
                    result_error = res.code;
                }
            }
            free(merged);
            if(result_error != WAV_OK)
            {
                printf("Ошибка записи результатов\n");
                free(intervals);
                return result_error;
            }
            printf("Записано чанков: %d\n", count_chunks);
            printf("Суммарное время сохраненных аудио: %f с\n", save_time);
            printf("Обрезанное время аудио: %f%%\n", (duration - save_time) / duration * 100);
        }
        else
        {
            printf("Речь не обнаружена\n");
            printf("Записано чанков: 0\n");
            printf("Суммарное время сохраненных аудио: 0 с\n");
            printf("Обрезанное время аудио: 100%%\n");
        }
        free(intervals);
    }
    return result_error;
}
