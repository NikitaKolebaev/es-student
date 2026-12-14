#include "button-task/button-task.h"

#include <stddef.h>

#include "platform/platform.h"
#include "systime/systime.h"

// Новый уровень принимается, только если продержался столько микросекунд
#define BUTTON_DEBOUNCE_US 20000

typedef enum {
    BUTTON_STATE_RELEASED,
    BUTTON_STATE_PRESS_PENDING,    // «нажатие?»
    BUTTON_STATE_PRESSED,
    BUTTON_STATE_RELEASE_PENDING,  // «отпускание?»
} button_state_t;

// Всё, что задача помнит об одной кнопке
typedef struct {
    button_state_t state;
    uint64_t changed_us;           // когда уровень сменился в последний раз
    uint32_t press_count;
    button_task_callback_t on_press;
} button_data_t;

// У каждой кнопки своя машина состояний. Нулевое состояние — RELEASED,
// поэтому кнопка, которую не запускали, просто отпущена.
static button_data_t buttons[PLATFORM_BUTTON_COUNT];

static bool button_exists(platform_button_t button)
{
    return (unsigned)button < (unsigned)PLATFORM_BUTTON_COUNT;
}

// Единственное место, где меняется состояние; здесь же действия при входе
static void button_set_state(button_data_t *data, button_state_t state)
{
    data->state = state;

    switch (data->state)
    {
    case BUTTON_STATE_RELEASED:
        break;
    case BUTTON_STATE_PRESS_PENDING:
    case BUTTON_STATE_RELEASE_PENDING:
        // Запоминаем, когда уровень сменился: от этого момента считаем 20 мс
        data->changed_us = systime_us();
        break;
    case BUTTON_STATE_PRESSED:
        // Нажатие подтверждено: засчитываем и сообщаем тому, кто подписан
        data->press_count++;
        if (data->on_press != NULL)
        {
            data->on_press();
        }
        break;
    }
}

static void button_handle(platform_button_t button)
{
    button_data_t *data = &buttons[button];
    bool level_pressed = platform_button_read(button);

    switch (data->state)
    {
    case BUTTON_STATE_RELEASED:
        if (level_pressed)
        {
            button_set_state(data, BUTTON_STATE_PRESS_PENDING);
        }
        break;

    case BUTTON_STATE_PRESS_PENDING:
        if (!level_pressed)
        {
            // Это был дребезг или помеха
            button_set_state(data, BUTTON_STATE_RELEASED);
        }
        else if (systime_us() - data->changed_us >= BUTTON_DEBOUNCE_US)
        {
            button_set_state(data, BUTTON_STATE_PRESSED);
        }
        break;

    case BUTTON_STATE_PRESSED:
        if (!level_pressed)
        {
            button_set_state(data, BUTTON_STATE_RELEASE_PENDING);
        }
        break;

    case BUTTON_STATE_RELEASE_PENDING:
        if (level_pressed)
        {
            // Дребезг при отпускании: возвращаемся без действия при входе,
            // иначе нажатие засчиталось бы повторно
            data->state = BUTTON_STATE_PRESSED;
        }
        else if (systime_us() - data->changed_us >= BUTTON_DEBOUNCE_US)
        {
            button_set_state(data, BUTTON_STATE_RELEASED);
        }
        break;
    }
}

void button_task_init(platform_button_t button, button_task_callback_t on_press)
{
    if (!button_exists(button))
    {
        return;
    }

    buttons[button].on_press = on_press;
    buttons[button].press_count = 0;
    button_set_state(&buttons[button], BUTTON_STATE_RELEASED);
}

void button_task_handle(void)
{
    for (uint32_t i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        button_handle((platform_button_t)i);
    }
}

bool button_task_is_pressed(platform_button_t button)
{
    if (!button_exists(button))
    {
        return false;
    }

    // Пока отпускание не подтвердилось, кнопку считаем нажатой
    return buttons[button].state == BUTTON_STATE_PRESSED ||
           buttons[button].state == BUTTON_STATE_RELEASE_PENDING;
}

uint32_t button_task_get_press_count(platform_button_t button)
{
    return button_exists(button) ? buttons[button].press_count : 0;
}