#ifndef LED_H
#define LED_H

#include <stdint.h>

#define LED_PIN_RED         13
#define LED_PIN_GREEN       12
#define LED_PIN_BLUE        11

// Umbrales de voltaje de batería 18650 (en mV)
#define BATTERY_FULL        4200  // 100% carga
#define BATTERY_GOOD        3700  // ~50% carga
#define BATTERY_LOW         3400  // ~20% carga
#define BATTERY_CRITICAL    3200  // <10% carga

// Inicializa los pines del LED y el ADC para lectura de VSYS
void led_init(void);

// Lee el voltaje de la batería en mV desde VSYS (ADC3/GP29)
uint16_t led_read_battery_mv(void);

// Actualiza el color del LED según el voltaje de batería
void led_update_battery_status(void);

// Control manual de colores
void led_set_color(uint8_t red, uint8_t green, uint8_t blue);
void led_off(void);

#endif // LED_H
