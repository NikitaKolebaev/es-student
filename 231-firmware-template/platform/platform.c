#include "platform/platform.h"

#include "pico/stdlib.h"

// Всё, что известно о подключении светодиода и кнопки, записано здесь
#define LED_PIN PICO_DEFAULT_LED_PIN
#define BUTTON_PIN 15

void platform_init(void)
{
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);
}

void platform_led_set(bool on)
{
    gpio_put(LED_PIN, on);
}

bool platform_button_read(void)
{
    // Кнопка замыкает вывод на землю: нажатой соответствует ноль
    return !gpio_get(BUTTON_PIN);
}