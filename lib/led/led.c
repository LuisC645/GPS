#include "led.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#include "pico/stdlib.h"

void led_init(void) {
    // Configurar pines del LED como salida
    gpio_init(LED_PIN_RED);
    gpio_set_dir(LED_PIN_RED, GPIO_OUT);
    gpio_init(LED_PIN_GREEN);
    gpio_set_dir(LED_PIN_GREEN, GPIO_OUT);
    gpio_init(LED_PIN_BLUE);
    gpio_set_dir(LED_PIN_BLUE, GPIO_OUT);
    
    // Apagar LED inicialmente
    led_off();
    
    // Inicializar ADC para lectura de VSYS
    adc_init();
    adc_gpio_init(29);  // GP29 es ADC3, conectado a VSYS/3
}

uint16_t led_read_battery_mv(void) {
    // Seleccionar canal ADC3 (GP29)
    adc_select_input(3);
    
    // Leer valor ADC (0-4095 para 12-bit)
    uint16_t adc_raw = adc_read();
    
    // Convertir a voltaje: ADC lee VSYS/3, entonces multiplicamos por 3
    // Referencia ADC = 3.3V, resolución = 4096 (12-bit)
    float adc_voltage = (adc_raw * 3.3f) / 4096.0f;
    float vsys_voltage = adc_voltage * 3.0f;
    
    // Retornar en milivoltios
    return (uint16_t)(vsys_voltage * 1000.0f);
}

void led_update_battery_status(void) {
    uint16_t battery_mv = led_read_battery_mv();
    
    if (battery_mv >= BATTERY_FULL) {
        // Verde: batería llena
        led_set_color(0, 1, 0);
    } else if (battery_mv >= BATTERY_GOOD) {
        // Azul: batería buena
        led_set_color(0, 0, 1);
    } else if (battery_mv >= BATTERY_LOW) {
        // Amarillo: batería media
        led_set_color(1, 1, 0);
    } else {
        // Rojo: batería baja/crítica
        led_set_color(1, 0, 0);
    }
}

void led_set_color(uint8_t red, uint8_t green, uint8_t blue) {
    gpio_put(LED_PIN_RED, red);
    gpio_put(LED_PIN_GREEN, green);
    gpio_put(LED_PIN_BLUE, blue);
}

void led_off(void) {
    led_set_color(0, 0, 0);
}
