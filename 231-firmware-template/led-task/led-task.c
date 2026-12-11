#include "led-task.h"

#include "pico/stdlib.h"

#define LED_DEFAULT_PERIOD_MS 1000

// Состояние задачи: внутреннее связывание, только для этого файла
static led_state_t led_state;
static uint32_t period_ms;
static uint64_t half_period_us;
static uint64_t last_toggle_us;

// Вывод светодиода знает только этот модуль
static void led_set(bool on)
{
    gpio_put(PICO_DEFAULT_LED_PIN, on);
}

// Проверка периода: true, если пора срабатывать.
// Следующее срабатывание отсчитывается от прошлого, а не от «сейчас»,
// поэтому опоздания не накапливаются.
static bool period_elapsed(uint64_t *last_us, uint64_t period_us)
{
    uint64_t now_us = time_us_64();

    if (now_us - *last_us < period_us)
    {
        return false;
    }

    *last_us += period_us;

    // Отстали больше чем на период: пропущенные срабатывания не догоняем,
    // а начинаем отсчёт заново от текущего момента
    if (now_us - *last_us >= period_us)
    {
        *last_us = now_us;
    }

    return true;
}

void led_task_init(void)
{
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);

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
        last_toggle_us = time_us_64() - half_period_us;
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
    // С нулевым периодом светодиод переключался бы
    // на каждой итерации: такой период не принимается
    if (new_period_ms == 0)
    {
        return false;
    }

    period_ms = new_period_ms;
    // Полупериод в микросекундах: period_ms * 1000 / 2
    half_period_us = (uint64_t)new_period_ms * 500;
    return true;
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
        // Светодиод установлен при входе в состояние, делать нечего
        break;
    case LED_STATE_BLINK:
        // Каждые полпериода переключаем светодиод
        if (period_elapsed(&last_toggle_us, half_period_us))
        {
            led_set(!gpio_get(PICO_DEFAULT_LED_PIN));
        }
        break;
    }
}