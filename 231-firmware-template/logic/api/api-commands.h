#pragma once

#include <stdint.h>

#include "stdio-text-protocol/stdio-text-protocol.h"

// Обработчик команды: получает имя и аргументы
typedef void (*api_callback_t)(const command_t *command);

// Запись таблицы команд: имя, справка для help и обработчик
typedef struct
{
    const char *name;
    const char *help;
    api_callback_t callback;
} api_command_t;

// Таблица команд прибора. Определена в api-callbacks.c, константная,
// поэтому открывать её через extern безопасно.
extern const api_command_t api_commands[];
extern const uint32_t api_command_count;