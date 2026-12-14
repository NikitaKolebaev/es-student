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

static button_state_t button_state;
static uint64_t changed_us;      // когда уровень сменился в последний раз
static uint32_t press_count;
static button_task_callback_t press_callback;

// Единственное место, где меняется состояние; здесь же действия при входе
static void button_set_state(button_state_t state)
{
    button_state = state;

    switch (button_state)
    {
    case BUTTON_STATE_RELEASED:
        break;
    case BUTTON_STATE_PRESS_PENDING:
    case BUTTON_STATE_RELEASE_PENDING:
        // Запоминаем, когда уровень сменился: от этого момента считаем 20 мс
        changed_us = systime_us();
        break;
    case BUTTON_STATE_PRESSED:
        // Нажатие подтверждено: засчитываем и сообщаем тому, кто подписан
        press_count++;
        if (press_callback != NULL)
        {
            press_callback();
        }
        break;
    }
}

void button_task_init(button_task_callback_t on_press)
{
    press_callback = on_press;
    press_count = 0;
    button_set_state(BUTTON_STATE_RELEASED);
}

void button_task_handle(void)
{
    bool level_pressed = platform_button_read();

    switch (button_state)
    {
    case BUTTON_STATE_RELEASED:
        if (level_pressed)
        {
            button_set_state(BUTTON_STATE_PRESS_PENDING);
        }
        break;

    case BUTTON_STATE_PRESS_PENDING:
        if (!level_pressed)
        {
            // Это был дребезг или помеха
            button_set_state(BUTTON_STATE_RELEASED);
        }
        else if (systime_us() - changed_us >= BUTTON_DEBOUNCE_US)
        {
            button_set_state(BUTTON_STATE_PRESSED);
        }
        break;

    case BUTTON_STATE_PRESSED:
        if (!level_pressed)
        {
            button_set_state(BUTTON_STATE_RELEASE_PENDING);
        }
        break;

    case BUTTON_STATE_RELEASE_PENDING:
        if (level_pressed)
        {
            // Дребезг при отпускании: возвращаемся без действия при входе,
            // иначе нажатие засчиталось бы повторно
            button_state = BUTTON_STATE_PRESSED;
        }
        else if (systime_us() - changed_us >= BUTTON_DEBOUNCE_US)
        {
            button_set_state(BUTTON_STATE_RELEASED);
        }
        break;
    }
}

bool button_task_is_pressed(void)
{
    // Пока отпускание не подтвердилось, кнопку считаем нажатой
    return button_state == BUTTON_STATE_PRESSED ||
           button_state == BUTTON_STATE_RELEASE_PENDING;
}

uint32_t button_task_get_press_count(void)
{
    return press_count;
}