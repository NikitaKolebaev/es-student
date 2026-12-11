// button-task.h — задача кнопки: подавление дребезга без ожидания
#pragma once

#include <stdbool.h>
#include <stdint.h>

void button_task_init(void);
void button_task_handle(void);

// Нажата ли кнопка (с учётом подавления дребезга)
bool button_task_is_pressed(void);

// Сколько нажатий засчитано с момента сброса
uint32_t button_task_get_press_count(void);