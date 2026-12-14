// button-task.h — задача кнопок: подавление дребезга без ожидания
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "platform/platform.h"

// Функция, которую задача вызывает на каждое нажатие
typedef void (*button_task_callback_t)(void);

// Начинает работу с кнопкой button. on_press может быть NULL:
// тогда о нажатиях никто не узнает.
void button_task_init(platform_button_t button, button_task_callback_t on_press);

// Один вызов обходит все кнопки платы
void button_task_handle(void);

// Нажата ли кнопка (с учётом подавления дребезга)
bool button_task_is_pressed(platform_button_t button);

// Сколько нажатий кнопки засчитано с момента сброса
uint32_t button_task_get_press_count(platform_button_t button);