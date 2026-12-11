#include "wav.h"
#include "vad.h"
int main(int argc, char *argv[])
{
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
    #endif
    if(argc != 2)
    {
        printf("Неправильный ввод имени файла");
        return 1;
    }
    const char *input_data = argv[1]; 
    struct WavAudio test_audio = {0};
    struct WavResult test_read = wav_read(input_data, &test_audio);
    int result_error = test_read.code;
    switch (result_error)
    {
    case WAV_OK:
        printf("Файл прочитан успешно\n");
        break;
    case WAV_IO_ERROR:
        printf("Ошибка получения путь к файлу");
        break;
    case WAV_INVALID_FILE:
        printf("Некоректный файл");
        break; 
    case WAV_UNSUPPORTED_FORMAT:
        printf("Данный формат не поддерживается, нужен .wav");
        break;
    case WAV_OUT_OF_MEMORY:
        printf("Переполнение памяти");
        break;   
    default:
        break;
    }
    if(result_error == 0)
    {
        struct WavResult res;
        int i, j = 0, k = 0;
        int start = 0;
        int current_flag;  
        int count_chunks = 0;  
        double save_time = 0, duration = 0;  
        const size_t min_pause_ms = 500;
        const size_t max_pause_samples = min_pause_ms * SAMPLE_RATE_HZ / 1000;
        double start_sec, end_sec;
        char path[64];
        size_t max_count_frame = count_frame(test_audio.sample_count);
        struct Frame *frame = malloc(sizeof(*frame) * max_count_frame);
        size_t count_clear_frame = frame_analyze(test_audio.samples, test_audio.sample_count, frame);
        int *speech_flags = malloc(count_clear_frame * sizeof(*speech_flags));
        struct SpeechInterval *intervals = malloc(sizeof(*intervals) * (count_clear_frame));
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
            for(i = 1; i < j; i++)
            {
                if(intervals[i].start - intervals[k].end < max_pause_samples)
                    intervals[k].end = intervals[i].end;
                else
                {
                    k++;
                    intervals[k] = intervals[i];
                }
            }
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
                // if(intervals[i].end - intervals[i].start > max_interval)
                // {
                //     max_interval = intervals[i].end - intervals[i].start;
                //     max_number = i;
                // }
            }
            // wav_write("outputdata/max_chunk_test.wav", &test_audio.samples[intervals[max_number].start], intervals[max_number].end - intervals[max_number].start);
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
    wav_free(&test_audio);
    return result_error;
}