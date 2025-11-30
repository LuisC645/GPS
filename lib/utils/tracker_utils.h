#ifndef TRACKER_UTILS_H
#define TRACKER_UTILS_H

#include <stdint.h>

/**
 * @brief Imprime el menú inicial de la aplicación.
 */
void tracker_print_menu(void);

/**
 * @brief Borra la región de EEPROM usada para logs de GPS
 *        y reinicia índices de log (head/count) pasados por referencia.
 *
 * @param log_head  puntero al índice de escritura
 * @param log_count puntero al contador de registros válidos
 */
void gpslog_clear_region(uint16_t *log_head, uint16_t *log_count);

/**
 * @brief Convierte un voltaje de batería (mV) en un porcentaje 0–100%.
 *        Usa los umbrales BATTERY_CRITICAL y BATTERY_FULL (definidos en led.h).
 */
uint8_t battery_mv_to_percent(uint16_t mv);

#endif // TRACKER_UTILS_H
