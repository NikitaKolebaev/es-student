#include "button-task.h"

#include "pico/stdlib.h"

#include "systime/systime.h"

#include "led-task.h"

// Кнопка замыкает GP15 на землю
#define BUTTON_PIN 15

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
        // Нажатие подтверждено: засчитываем и переключаем светодиод
        press_count++;
        led_task_next_state();
        break;
    }
}

void button_task_init(void)
{
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    press_count = 0;
    button_set_state(BUTTON_STATE_RELEASED);
}

void button_task_handle(void)
{
    // Нажатая кнопка замыкает вывод на землю и даёт ноль
    bool level_pressed = !gpio_get(BUTTON_PIN);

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
            // дребезг при отпускании: возвращаемся без действия при входе,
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