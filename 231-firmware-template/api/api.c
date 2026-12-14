#include "api.h"

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "device/device.h"
#include "profiling/profiling.h"
#include "systime/systime.h"

#include "button-task.h"
#include "firmware.h"
#include "led-task.h"
#include "pi-task.h"

// ---------- Типы ----------

// Обработчик команды: получает имя и аргументы
typedef void (*api_callback_t)(const command_t *command);

// Команда прибора: имя, справка для help и обработчик
typedef struct
{
    const char *name;
    const char *help;
    api_callback_t callback;
} api_command_t;

// ---------- Разбор числа ----------

// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.
static bool parse_u32(const char *text, uint32_t *value)
{
    // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
    if (!isdigit((unsigned char)text[0]))
    {
        return false;
    }

    char *end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);

    // после числа остались символы или число не поместилось
    if (*end != '\0' || errno == ERANGE || number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;
    return true;
}

// ---------- Info, uptime ----------

static void cmd_info(const command_t *command)
{
    (void)command;

    device_info_t info;
    device_get_info(&info);

    printf("name: %s\n", FIRMWARE_NAME);
    printf("version: %s\n", FIRMWARE_VERSION);
    printf("project: %s\n", FIRMWARE_PROJECT);
    printf("repo: %s\n", FIRMWARE_REPO);
    printf("board: %s\n", info.board);
    printf("serial: %s\n", info.serial);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",
           (unsigned)info.manufacturer, (unsigned)info.part, (unsigned)info.revision);
    printf("pico-sdk: %s\n", info.sdk_version);
}

static void cmd_uptime(const command_t *command)
{
    (void)command;
    printf("uptime: %llu ms\n", (unsigned long long)systime_ms());
}

// ---------- Светодиод ----------

static const char *led_state_name(led_state_t state)
{
    switch (state)
    {
    case LED_STATE_OFF:   return "off";
    case LED_STATE_ON:    return "on";
    case LED_STATE_BLINK: return "blink";
    }
    return "?";
}

// Ответ всех команд светодиода: состояние и период
static void print_led_state(void)
{
    printf("led: %s, period %lu ms\n",
           led_state_name(led_task_get_state()),
           (unsigned long)led_task_get_period_ms());
}

static void cmd_led_enable(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_ON);
    print_led_state();
}

static void cmd_led_disable(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_OFF);
    print_led_state();
}

static void cmd_led_blink(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_BLINK);
    print_led_state();
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period_ms;

    if (command->argc != 1 || !parse_u32(command->argv[0], &period_ms))
    {
        printf("error: usage led_period <period_ms>\n");
        return;
    }

    // годится ли такой период, решает задача светодиода
    if (!led_task_set_period_ms(period_ms))
    {
        printf("error: period_ms must be greater than 0\n");
        return;
    }

    print_led_state();
}

// ---------- Кнопка ----------

static void cmd_button(const command_t *command)
{
    (void)command;
    printf("button: %s, presses %lu\n",
           button_task_is_pressed() ? "pressed" : "released",
           (unsigned long)button_task_get_press_count());
}

// ---------- Число π ----------

#define PI_DEFAULT_TERMS 1000000

static void cmd_pi_start(const command_t *command)
{
    uint32_t terms = PI_DEFAULT_TERMS;

    // Не больше одного аргумента, и он должен быть числом
    if (command->argc > 1 ||
        (command->argc == 1 && !parse_u32(command->argv[0], &terms)))
    {
        printf("error: usage pi_start [<terms>]\n");
        return;
    }

    if (terms == 0)
    {
        printf("error: terms must be greater than 0\n");
        return;
    }

    if (!pi_task_start(terms))
    {
        printf("error: pi is busy\n");
        return;
    }

    printf("pi: started, %lu terms\n", (unsigned long)terms);
}

static void cmd_pi(const command_t *command)
{
    (void)command;

    switch (pi_task_get_state())
    {
    case PI_STATE_NOT_STARTED:
        printf("pi: not started\n");
        break;
    case PI_STATE_RUNNING:
        printf("pi: running\n");
        break;
    case PI_STATE_DONE:
    {
        double value;
        uint32_t time_ms;
        pi_task_get_result(&value, &time_ms);
        printf("pi: %.9f in %lu ms\n", value, (unsigned long)time_ms);
        break;
    }
    }
}

// ---------- Профилирование ----------

// cmd_profiling: в выключенной сборке только сообщение
static void cmd_profiling(const command_t *command)
{
    (void)command;

#if PROFILING_ENABLED
    for (uint32_t id = 0; id < PROFILING_MAX_STOPWATCHES; id++)
    {
        profiling_result_t result;
        if (profiling_get(id, &result))
        {
            printf("%-10s count %-10lu mean %.2f us  max %lu us\n",
                   result.name,
                   (unsigned long)result.count,
                   (double)result.mean_us,
                   (unsigned long)result.max_us);
        }
    }
#else
    printf("profiling is disabled in this build\n");
#endif
}

static void cmd_profiling_reset(const command_t *command)
{
    (void)command;
    profiling_reset();
    printf("profiling reset\n");
}

// ---------- Таблица команд ----------

// help в таблице нет: его выполняет api_handle() сама
static const api_command_t api_commands[] = {
    {"info",            "device passport",                          cmd_info},
    {"uptime",          "time since reset",                         cmd_uptime},
    {"led_enable",      "turn led on",                              cmd_led_enable},
    {"led_disable",     "turn led off",                             cmd_led_disable},
    {"led_blink",       "make led blink",                           cmd_led_blink},
    {"led_period",      "set blink period: led_period <period_ms>", cmd_led_period},
    {"button",          "button state and press count",             cmd_button},
    {"pi_start",        "start pi calculation: pi_start [<terms>]", cmd_pi_start},
    {"pi",              "pi result or calculation state",           cmd_pi},
    {"profiling",       "stopwatch results",                        cmd_profiling},
    {"profiling_reset", "reset stopwatch results",                  cmd_profiling_reset},
};

static const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);

// Печатает строку справки: имя в колонке шириной 16 символов, затем справка
static void print_help_line(const char *name, const char *help)
{
    printf("%-16s %s\n", name, help);
}

static void cmd_help(void)
{
    print_help_line("help", "list of commands");

    for (uint32_t i = 0; i < api_command_count; i++)
    {
        print_help_line(api_commands[i].name, api_commands[i].help);
    }
}

// ---------- Точка входа модуля ----------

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
        cmd_help();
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