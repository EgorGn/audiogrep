#include "header/wav.h"
#include "header/vad.h"
int main(int argc, char *argv[])
{
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
    #endif
    if(argc != 2)
    {
        printf("Укажи путь к одному WAV-файлу\n");
        return 1;
    }
    const char *input_data = argv[1]; 
    struct WavAudio test_audio = {0};
    struct WavResult test_read = wav_read(input_data, &test_audio);
    int result_error = test_read.code;
    int clear_result;
    switch (result_error)
    {
    case WAV_OK:
        #ifdef _WIN32
            clear_result = system("del /q \"outputdata\\*\"");
        #else
            clear_result = system("find outputdata -mindepth 1 -maxdepth 1 -type f -delete");
        #endif
        if(clear_result != 0)
        {
            printf("Не удалось очистить outputdata\n");
            result_error = WAV_IO_ERROR;
            break;
        }
        printf("Файл прочитан успешно\n");
        result_error = procces_audio(test_audio, test_read);
        break;
    case WAV_IO_ERROR:
        printf("Не удалось открыть или прочитать файл\n");
        break;
    case WAV_INVALID_FILE:
        printf("Некорректный WAV-файл\n");
        break; 
    case WAV_UNSUPPORTED_FORMAT:
        printf("Нужен WAV PCM, 16 кГц, 16 бит, моно\n");
        break;
    case WAV_OUT_OF_MEMORY:
        printf("Не удалось выделить память\n");
        break;   
    default:
        break;
    }
    wav_free(&test_audio);
    return result_error;
}
