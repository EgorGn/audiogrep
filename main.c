#include "audiogrep.h"
int main(int argc, char *argv[])
{
    SetConsoleOutputCP(CP_UTF8);
    if(argc != 2)
    {
        printf("Неправильный ввод имени файла");
        return 1;
    }
    const char *input_data = argv[1]; 
    struct WavAudio test_audio = {0};
    struct WavResult test_write = wav_read(input_data, &test_audio);
    int result_error = test_write.code;
    switch (result_error)
    {
    case WAV_OK:
        printf("Файл прочитан успешно");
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
        printf("Samples: %zu\n", test_audio.sample_count);
        printf("Duration: %f\n", (double)test_audio.sample_count / SAMPLE_RATE_HZ);
    }
    wav_free(&test_audio);
    return result_error;
}