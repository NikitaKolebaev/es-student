#include "api/api.h"

#include <stdio.h>
#include <string.h>

#include "api/api-commands.h"

// Печатает строку справки: имя в колонке шириной 16 символов, затем справка
static void print_help_line(const char *name, const char *help)
{
    printf("%-16s %s\n", name, help);
}

static void print_help(void)
{
    print_help_line("help", "list of commands");

    for (uint32_t i = 0; i < api_command_count; i++)
    {
        print_help_line(api_commands[i].name, api_commands[i].help);
    }
}

void api_handle(const command_t *command)
{
    // 1. Команда принята не целиком: выполнять нельзя
    if (command->truncated)
    {
        printf("error: command longer than 63 characters or 4 arguments\n");
        return;
    }

    // 2. help выполняем сами
    if (strcmp(command->name, "help") == 0)
    {
        print_help();
        return;
    }

    // 3. Ищем команду в таблице
    for (uint32_t i = 0; i < api_command_count; i++)
    {
        if (strcmp(command->name, api_commands[i].name) == 0)
        {
            api_commands[i].callback(command);
            return;
        }
    }

    // 4. Такой команды нет
    printf("error: unknown command '%s', try help\n", command->name);
}