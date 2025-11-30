#include "lib/utils/tracker_utils.h"

#include <stdio.h>
#include "pico/stdlib.h"

#include "lib/eeprom/eeprom.h"
#include "lib/gpslog/gpslog.h"
#include "lib/led/led.h"

void tracker_print_menu(void) {
    printf("\n=== LOGGER GPS + EEPROM + BATERIA ===\n");
    printf("Escriba START para abrir la consola de comandos.\n\n");
}

void gpslog_clear_region(uint16_t *log_head, uint16_t *log_count) {
    uint32_t total_bytes = (uint32_t)GPSLOG_MAX_RECORDS * (uint32_t)GPSLOG_RECORD_SIZE;
    if (total_bytes > EEPROM_SIZE_BYTES) {
        total_bytes = EEPROM_SIZE_BYTES;
    }

    uint8_t buffer[EEPROM_PAGE_SIZE];
    for (int i = 0; i < EEPROM_PAGE_SIZE; i++) {
        buffer[i] = 0xFF;
    }

    uint32_t addr = 0;
    while (addr < total_bytes) {
        uint16_t chunk = EEPROM_PAGE_SIZE;
        if (addr + chunk > total_bytes) {
            chunk = (uint16_t)(total_bytes - addr);
        }

        eeprom_status_t st = eeprom_write_block((uint16_t)addr, buffer, chunk);
        if (st != EEPROM_OK) {
            break;  // si falla, salimos
        }
        addr += chunk;
    }

    if (log_head)  *log_head  = 0;
    if (log_count) *log_count = 0;
}

/* mapea mV -> % usando BATTERY_CRITICAL y BATTERY_FULL de led.h */
uint8_t battery_mv_to_percent(uint16_t mv) {
    if (mv <= BATTERY_CRITICAL) return 0;
    if (mv >= BATTERY_FULL)     return 100;

    float num  = (float)(mv - BATTERY_CRITICAL);
    float den  = (float)(BATTERY_FULL - BATTERY_CRITICAL);
    float norm = num / den;
    uint8_t pct = (uint8_t)(norm * 100.0f + 0.5f);
    if (pct > 100) pct = 100;
    return pct;
}
