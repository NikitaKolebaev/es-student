#pragma once

#include <stdbool.h>

// Кнопки платы. Сколько их, знает только platform.
typedef enum {
    PLATFORM_BUTTON_1,
    PLATFORM_BUTTON_2,
    PLATFORM_BUTTON_COUNT,
} platform_button_t;

// Запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void);

void platform_led_set(bool on);

// Нажата ли кнопка сейчас, без подавления дребезга.
// Несуществующая кнопка считается отпущенной.
bool platform_button_read(platform_button_t button);