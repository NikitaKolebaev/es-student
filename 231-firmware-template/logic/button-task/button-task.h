// button-task.h — задача кнопки: подавление дребезга без ожидания
#pragma once

#include <stdbool.h>
#include <stdint.h>

// Функция, которую задача вызывает на каждое нажатие
typedef void (*button_task_callback_t)(void);

// on_press может быть NULL: тогда о нажатии никто не узнает
void button_task_init(button_task_callback_t on_press);
void button_task_handle(void);

// Нажата ли кнопка (с учётом подавления дребезга)
bool button_task_is_pressed(void);

// Сколько нажатий засчитано с момента сброса
uint32_t button_task_get_press_count(void);