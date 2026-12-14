#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>

#include "pico/stdlib.h"

// Буфер строки: 63 символа и нулевой символ в конце
static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];

// Сколько символов сейчас в буфере
static uint32_t line_length = 0;

// Были ли отброшены символы сверх размера буфера
static bool line_overflow = false;

// Принятая команда. Её поля указывают внутрь буфера line
static command_t command;

void stdio_text_protocol_init(void)
{
    line_length = 0;
    line_overflow = false;
}

// Делит строку на слова на месте: пробелы заменяются нулевыми символами,
// а в command записываются указатели на начала слов
static void split_line(void)
{
    line[line_length] = '\0';

    command.name = NULL;
    command.argc = 0;
    command.truncated = line_overflow;
    for (uint32_t i = 0; i < STDIO_TEXT_PROTOCOL_MAX_ARGS; i++)
    {
        command.argv[i] = NULL;
    }

    // true, пока мы стоим в начале строки или после пробела
    bool word_start = true;

    for (uint32_t i = 0; i < line_length; i++)
    {
        if (line[i] == ' ')
        {
            line[i] = '\0';
            word_start = true;
            continue;
        }

        if (!word_start)
        {
            continue;
        }

        // Здесь начинается слово
        word_start = false;

        if (command.name == NULL)
        {
            command.name = &line[i];
        }
        else if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
        {
            command.argv[command.argc] = &line[i];
            command.argc++;
        }
        else
        {
            // Слово сверх четвёртого аргумента не сохраняем,
            // команда принята не целиком
            command.truncated = true;
        }
    }
}

const command_t *stdio_text_protocol_handle(void)
{
    // Читаем символ без ожидания; нет символа — возвращаем NULL
    int c = getchar_timeout_us(0);
    if (c == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    // Конец строки: \r или \n
    if (c == '\r' || c == '\n')
    {
        // Пустую строку пропускаем (в том числе второй символ пары \r\n)
        if (line_length == 0)
        {
            return NULL;
        }

        // Переводим строку в терминале
        printf("\n");

        split_line();

        // Буфер освобождаем, но команда остаётся в нём до следующего вызова
        line_length = 0;
        line_overflow = false;

        // Строка из одних пробелов: слов нет, команды нет
        if (command.name == NULL && !command.truncated)
        {
            return NULL;
        }

        // Строка из одних пробелов, но переполненная: имени нет,
        // а api всё равно должен получить команду с пометкой truncated
        if (command.name == NULL)
        {
            command.name = "";
        }

        return &command;
    }

    // Backspace (0x08 или 0x7f): убираем последний символ и стираем его на экране
    if (c == 0x08 || c == 0x7f)
    {
        if (line_length > 0)
        {
            line_length--;
            line_overflow = false;
            printf("\b \b");
        }
        return NULL;
    }

    // Печатный символ: кладём в буфер и повторяем в терминал
    if (c >= 0x20 && c <= 0x7e)
    {
        if (line_length < STDIO_TEXT_PROTOCOL_LINE_SIZE - 1)
        {
            line[line_length] = (char)c;
            line_length++;
            putchar(c);
        }
        else
        {
            // Буфер полон: символ не сохраняем и не повторяем,
            // строку помечаем как переполненную
            line_overflow = true;
        }
    }

    // Остальные управляющие символы протокол игнорирует
    return NULL;
}
