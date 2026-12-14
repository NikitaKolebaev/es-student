#include "led-task/led-task.h"

#include "platform/platform.h"
#include "systime/systime.h"

#define LED_DEFAULT_PERIOD_MS 1000

static led_state_t led_state;
static uint32_t period_ms;
static uint64_t half_period_us;
static uint64_t last_toggle_us;
static bool led_level;   // что сейчас выставлено на светодиоде

static void led_set(bool on)
{
    led_level = on;
    platform_led_set(on);
}

void led_task_init(void)
{
    led_task_set_period_ms(LED_DEFAULT_PERIOD_MS);
    led_task_set_state(LED_STATE_BLINK);
}

void led_task_set_state(led_state_t state)
{
    led_state = state;

    // Действие при входе: выполняется один раз, в момент перехода
    switch (led_state)
    {
    case LED_STATE_OFF:
        led_set(false);
        break;
    case LED_STATE_ON:
        led_set(true);
        break;
    case LED_STATE_BLINK:
        // Метка в прошлом ровно на полупериод: первое переключение
        // случится на ближайшей итерации при любом периоде
        last_toggle_us = systime_us() - half_period_us;
        break;
    }
}

led_state_t led_task_get_state(void)
{
    return led_state;
}

void led_task_next_state(void)
{
    // Идём через set_state: действие при входе выполняется как при команде
    switch (led_state)
    {
    case LED_STATE_OFF:
        led_task_set_state(LED_STATE_ON);
        break;
    case LED_STATE_ON:
        led_task_set_state(LED_STATE_BLINK);
        break;
    case LED_STATE_BLINK:
        led_task_set_state(LED_STATE_OFF);
        break;
    }
}

bool led_task_set_period_ms(uint32_t new_period_ms)
{
    if (new_period_ms == 0)
    {
        return false;
    }

    period_ms = new_period_ms;
    // Полупериод в микросекундах: period_ms * 1000 / 2
    half_period_us = (uint64_t)new_period_ms * 500;
    return true;
}

// Круг периодов мигания, мс
static const uint32_t period_circle_ms[] = {250, 500, 1000};

void led_task_next_period(void)
{
    // Берём первое значение круга больше текущего периода; если такого нет,
    // возвращаемся к началу. Так круг работает и для периода,
    // заданного командой led_period, например 2000.
    uint32_t next_ms = period_circle_ms[0];

    for (uint32_t i = 0; i < sizeof(period_circle_ms) / sizeof(period_circle_ms[0]); i++)
    {
        if (period_circle_ms[i] > period_ms)
        {
            next_ms = period_circle_ms[i];
            break;
        }
    }

    led_task_set_period_ms(next_ms);
}

uint32_t led_task_get_period_ms(void)
{
    return period_ms;
}

void led_task_handle(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
    case LED_STATE_ON:
        break;
    case LED_STATE_BLINK:
        if (systime_period_elapsed(&last_toggle_us, half_period_us))
        {
            led_set(!led_level);
        }
        break;
    }
}