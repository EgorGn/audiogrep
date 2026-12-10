#include "wav.h"
#include "vad.h"
int main(int argc, char *argv[])
{
    int i;
    SetConsoleOutputCP(CP_UTF8);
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
        int start = 0;
        int current_flag;
        size_t max_count_frame = count_frame(test_audio.sample_count);
        struct Frame *frame = malloc(sizeof(*frame) * max_count_frame);
        size_t count_clear_frame = frame_analyze(test_audio.samples, test_audio.sample_count, frame);
        int *speech_flags = malloc(count_clear_frame * sizeof(*speech_flags));
        if(classify_frame(frame, count_clear_frame, 10.0, speech_flags))
        {
            printf("Ошибка вычисления уровня шума");
             return 1;
        }
        current_flag = *speech_flags;
        for(i = 1; i < count_clear_frame; i++)
        {
            if(current_flag != speech_flags[i])
            {
                printf("[%d, %d)\n", start, i);
                start = i;
            } 
        }
        printf("Количество обработанных фрэймов %zu\n", count_clear_frame);
        printf("Samples: %zu\n", test_audio.sample_count);
        printf("Duration: %f\n", (double)test_audio.sample_count / SAMPLE_RATE_HZ);
    }
    wav_free(&test_audio);
    return result_error;
}