#include "header/wav.h"
#include "header/vad.h"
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
        #ifdef _WIN32
        system("del /q \"outputdata\\*\"");
        #else
            system("find outputdata -mindepth 1 -maxdepth 1 -type f -delete");
        #endif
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
    result_error = procces_audio(test_audio, test_read);
    wav_free(&test_audio);
    return result_error;
}