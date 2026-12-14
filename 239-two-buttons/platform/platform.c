#include "platform/platform.h"

#include "pico/stdlib.h"

// Всё, что известно о подключении светодиода и кнопок, записано здесь
#define LED_PIN PICO_DEFAULT_LED_PIN

// Выводы кнопок по номерам из platform_button_t.
// Кнопка замыкает свой вывод на землю.
static const uint button_pins[PLATFORM_BUTTON_COUNT] = {
    [PLATFORM_BUTTON_1] = 15,
    [PLATFORM_BUTTON_2] = 14,
};

void platform_init(void)
{
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    for (uint32_t i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        gpio_init(button_pins[i]);
        gpio_set_dir(button_pins[i], GPIO_IN);
        gpio_pull_up(button_pins[i]);
    }
}

void platform_led_set(bool on)
{
    gpio_put(LED_PIN, on);
}

bool platform_button_read(platform_button_t button)
{
    if ((unsigned)button >= (unsigned)PLATFORM_BUTTON_COUNT)
    {
        return false;
    }

    // Нажатой кнопке соответствует ноль на выводе
    return !gpio_get(button_pins[button]);
}