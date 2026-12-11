#include "header/wav.h"
#include "header/vad.h"

int merge_interval(struct SpeechInterval *intervals, int j, const size_t max_pause_samples, const size_t max_size_chunk_sec)
{
    int i, k = 0; 
    size_t size_pause;

    for(i = 1; i < j; i++)
    {
        if(intervals[i].start - intervals[k].end < max_pause_samples && intervals[i].end - intervals[k].start < max_size_chunk_sec)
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
int procces_audio(struct WavAudio test_audio, struct WavResult test_read)
{
    int result_error = test_read.code;
    if(result_error == 0)
    {
        struct WavResult res;
        int i, j = 0, k;
        int start = 0;
        int current_flag;  
        int count_chunks = 0;  
        double save_time = 0, duration = 0;  
        size_t size_interval;
        const size_t min_pause_ms = 500;
        const size_t max_size_chunk_sec = 25;
        const size_t max_pause_samples = min_pause_ms * SAMPLE_RATE_HZ / 1000;
        const size_t max_size_chunk_sample = max_size_chunk_sec * SAMPLE_RATE_HZ;
        double start_sec, end_sec;
        char path[64];
        size_t max_count_frame = count_frame(test_audio.sample_count);
        struct Frame *frame = malloc(sizeof(*frame) * max_count_frame);
        size_t count_clear_frame = frame_analyze(test_audio.samples, test_audio.sample_count, frame);
        if(count_clear_frame == 0)
        {
            printf("Не получилось поулчить фрэймы");
            return 1;
        }
        int *speech_flags = malloc(count_clear_frame * sizeof(*speech_flags));
        if(speech_flags == NULL)
        {
            printf("Ошибка выделения памяти под флаги шума");
            return 1;
        }
        struct SpeechInterval *intervals = malloc(sizeof(*intervals) * (count_clear_frame));
        if(intervals == NULL)
        {
            printf("Ошибка выделения памяти под интервалы шума");
            return 1;
        }
        if(classify_frame(frame, count_clear_frame, 10.0, speech_flags))
        {
            printf("Ошибка вычисления уровня шума");
             return 1;
        }
        free(frame);
        current_flag = *speech_flags;

        for(i = 1; i < count_clear_frame; i++)
        {
            if(current_flag != speech_flags[i])
            {
                if(speech_flags[i] == 0)
                {
                    intervals[j].start = start * FRAME_SAMPLES;
                    intervals[j].end = i * FRAME_SAMPLES;
                    size_interval = intervals[j].end - intervals[j].start;
                    while(size_interval > max_size_chunk_sample)
                    {
                        intervals[j].end = intervals[j].start + max_size_chunk_sample;
                        intervals[j + 1].start = intervals[j].end;
                        intervals[j + 1].end = intervals[j + 1].start + size_interval - max_size_chunk_sample;
                        j++;
                        size_interval = intervals[j].end - intervals[j].start;
                    }
                    j++;
                }
                start = i;
                current_flag = speech_flags[i];
            } 
        }
        free(speech_flags);
        if(current_flag == 1)
        {
            intervals[j].start = start * FRAME_SAMPLES;
            intervals[j].end = test_audio.sample_count;
            size_interval = intervals[j].end - intervals[j].start;
            while(size_interval > max_size_chunk_sample)
            {
                intervals[j].end = intervals[j].start + max_size_chunk_sample;
                intervals[j + 1].start = intervals[j].end;
                intervals[j + 1].end = intervals[j + 1].start + size_interval - max_size_chunk_sample;
                j++;
                size_interval = intervals[j].end - intervals[j].start;
            }
            j++;  
        }
        duration = (double)test_audio.sample_count / SAMPLE_RATE_HZ;
        printf("Количество обработанных фрэймов %zu\n", count_clear_frame);
        printf("Количество сэмплов: %zu\n", test_audio.sample_count);
        printf("Длительность: %f\n", duration);
        if(j > 0)
        {
            size_t max_interval = 0;
            int max_number = -1;

            FILE *csv = fopen("outputdata/segments.csv", "w");
            if(csv == NULL)
            {
                printf("Не удалось создать csv файл");
                return 1;
            }
            fprintf(csv, "chunk_file|orig_start_sec|orig_end_sec|duration_sec\n");
            k = merge_interval(intervals, j, max_pause_samples, max_size_chunk_sample);
            for(i = 0; i < k + 1; i++)
            {
                snprintf(path, sizeof path, "outputdata/test_chunk%d.wav", i + 1);
                start_sec = (double)intervals[i].start / (double)SAMPLE_RATE_HZ;
                end_sec = (double)intervals[i].end / (double)SAMPLE_RATE_HZ;
                res = wav_write(path, &test_audio.samples[intervals[i].start], intervals[i].end - intervals[i].start);
                if(res.code == 0)
                {
                    fprintf(csv, "%s|%.3f|%.3f|%.3f\n", path, start_sec, end_sec, end_sec - start_sec);
                    save_time += end_sec - start_sec;
                    count_chunks++;
                }
            }
            printf("Записано чанков: %d\n", count_chunks);
            fclose(csv);
            printf("Суммарное время сохраненных аудио: %f с\n", save_time);
            printf("Обрезанное время аудио: %f%%\n", (duration - save_time) / duration * 100);
        }
        else
        {
            printf("В аудиозаписи только шум");
            printf("Записано чанков: 0");
            printf("Суммарное время сохраненных аудио: 0");
            printf("Обрезанное время аудио: 0%%");
        }
        free(intervals);
    }
    return result_error;
}
