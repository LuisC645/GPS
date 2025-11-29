#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "lib/led/led.h"

#define BATTERY_ADC_PIN     29
#define BATTERY_ADC_INPUT   3
#define BATTERY_VOLTAGE_MAX 4200
#define BATTERY_VOLTAGE_MIN 3200
#define ADC_VREF_MV         3300
#define ADC_RESOLUTION      4096
#define VOLTAGE_DIVIDER     3.0f

void battery_init(void)
{
    adc_init();
    adc_gpio_init(BATTERY_ADC_PIN);
    adc_select_input(BATTERY_ADC_INPUT);
}

uint16_t battery_read_voltage_mv(void)
{
    uint16_t adc_raw = adc_read();
    float voltage_adc = (adc_raw * ADC_VREF_MV) / (float)ADC_RESOLUTION;
    float voltage_battery = voltage_adc * VOLTAGE_DIVIDER;
    return (uint16_t)voltage_battery;
}

uint8_t battery_get_percent(void)
{
    uint16_t voltage = battery_read_voltage_mv();
    
    if (voltage >= BATTERY_VOLTAGE_MAX) return 100;
    if (voltage <= BATTERY_VOLTAGE_MIN) return 0;
    
    uint16_t range = BATTERY_VOLTAGE_MAX - BATTERY_VOLTAGE_MIN;
    uint16_t level = voltage - BATTERY_VOLTAGE_MIN;
    
    return (level * 100) / range;
}

int main() 
{
    // Inicializar batería y LED
    battery_init();
    led_init(LED_COMMON_CATHODE);
    
    // Test rápido de colores
    led_green();
    sleep_ms(1000);
    led_yellow();
    sleep_ms(1000);
    led_red();
    sleep_ms(1000);
    
    // Loop principal
    while (1) {
        uint16_t voltage = battery_read_voltage_mv();
        uint8_t percent = battery_get_percent();
        
        // Actualizar LED
        led_set_percent(percent);
        
        sleep_ms(2000);
    }
    
    return 0;
}
