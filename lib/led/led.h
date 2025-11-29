#ifndef LED_H
#define LED_H

#include <stdint.h>
#include <stdbool.h>

/* ========== PINES ========== */
#define LED_PIN_RED         13
#define LED_PIN_GREEN       12
#define LED_PIN_BLUE        11

#define LED_PWM_FREQ        1000
#define LED_PWM_MAX         255

typedef enum {
    LED_COMMON_CATHODE,
    LED_COMMON_ANODE
} led_type_t;

typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} rgb_color_t;

bool led_init(led_type_t type);
void led_set_color(rgb_color_t color);
void led_set_percent(uint8_t battery_percent);
void led_off(void);
void led_green(void);
void led_yellow(void);
void led_red(void);
void led_set_brightness(uint8_t brightness);

#endif
