#include "led.h"
#include "pico/stdlib.h"
#include "hardware/pwm.h"

static led_type_t led_type = LED_COMMON_CATHODE;
static uint8_t global_brightness = 100;
static uint slice_red, slice_green, slice_blue;
static uint chan_red, chan_green, chan_blue;

static uint16_t apply_brightness(uint8_t value)
{
    uint16_t adjusted = (value * global_brightness) / 100;
    if (led_type == LED_COMMON_ANODE) {
        adjusted = LED_PWM_MAX - adjusted;
    }
    return adjusted;
}

static void set_pwm_level(uint slice, uint chan, uint8_t level)
{
    uint16_t adjusted = apply_brightness(level);
    pwm_set_chan_level(slice, chan, adjusted);
}

bool led_init(led_type_t type)
{
    led_type = type;

    gpio_set_function(LED_PIN_RED, GPIO_FUNC_PWM);
    gpio_set_function(LED_PIN_GREEN, GPIO_FUNC_PWM);
    gpio_set_function(LED_PIN_BLUE, GPIO_FUNC_PWM);

    slice_red = pwm_gpio_to_slice_num(LED_PIN_RED);
    slice_green = pwm_gpio_to_slice_num(LED_PIN_GREEN);
    slice_blue = pwm_gpio_to_slice_num(LED_PIN_BLUE);

    chan_red = pwm_gpio_to_channel(LED_PIN_RED);
    chan_green = pwm_gpio_to_channel(LED_PIN_GREEN);
    chan_blue = pwm_gpio_to_channel(LED_PIN_BLUE);

    uint32_t divider = 125000000 / (LED_PWM_FREQ * (LED_PWM_MAX + 1));
    pwm_set_clkdiv(slice_red, divider);
    pwm_set_clkdiv(slice_green, divider);
    pwm_set_clkdiv(slice_blue, divider);

    pwm_set_wrap(slice_red, LED_PWM_MAX);
    pwm_set_wrap(slice_green, LED_PWM_MAX);
    pwm_set_wrap(slice_blue, LED_PWM_MAX);

    led_off();

    pwm_set_enabled(slice_red, true);
    pwm_set_enabled(slice_green, true);
    pwm_set_enabled(slice_blue, true);

    return true;
}

void led_set_color(rgb_color_t color)
{
    set_pwm_level(slice_red, chan_red, color.red);
    set_pwm_level(slice_green, chan_green, color.green);
    set_pwm_level(slice_blue, chan_blue, color.blue);
}

void led_set_percent(uint8_t battery_percent)
{
    rgb_color_t color = {0, 0, 0};
    
    if (battery_percent > 100) battery_percent = 100;

    if (battery_percent >= 50) {
        color.green = 255;
        uint8_t norm = (100 - battery_percent) * 2;
        color.red = (norm * 255) / 100;
        color.blue = 0;
    } else {
        color.red = 255;
        uint8_t norm = battery_percent * 2;
        color.green = (norm * 255) / 100;
        color.blue = 0;
    }
    
    led_set_color(color);
}

void led_off(void)
{
    rgb_color_t color = {0, 0, 0};
    led_set_color(color);
}

void led_green(void)
{
    rgb_color_t color = {0, 255, 0};
    led_set_color(color);
}

void led_yellow(void)
{
    rgb_color_t color = {255, 255, 0};
    led_set_color(color);
}

void led_red(void)
{
    rgb_color_t color = {255, 0, 0};
    led_set_color(color);
}

void led_set_brightness(uint8_t brightness)
{
    if (brightness > 100) brightness = 100;
    global_brightness = brightness;
}
