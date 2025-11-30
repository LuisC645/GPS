#ifndef GPSLOG_H
#define GPSLOG_H

#include <stdint.h>
#include <stdbool.h>
#include "lib/eeprom/eeprom.h"

/**
 * Formato de registro de posición almacenado en EEPROM.
 *
 * Guardamos:
 *  - latitude   (float)
 *  - longitude  (float)
 *  - has_fix    (uint8_t, 0/1)
 *  - satellites (uint8_t)
 *  - reserved   (uint16_t, relleno)
 */

typedef struct __attribute__((packed)) {
    float   latitude;
    float   longitude;
    uint8_t has_fix;
    uint8_t satellites;
    uint16_t reserved;  // relleno, por si luego quieres ampliar
} gpslog_record_t;

#define GPSLOG_RECORD_SIZE   ((uint16_t)sizeof(gpslog_record_t))
#define GPSLOG_MAX_RECORDS   (EEPROM_SIZE_BYTES / GPSLOG_RECORD_SIZE)

/**
 * @brief Devuelve la dirección base en EEPROM para un índice de registro.
 */
static inline uint16_t gpslog_address_for_index(uint16_t index) {
    return (uint16_t)(index * GPSLOG_RECORD_SIZE);
}

/**
 * @brief Guarda un registro de posición en la EEPROM.
 *
 * @param index Índice de registro [0 .. GPSLOG_MAX_RECORDS-1]
 * @param rec   Puntero al registro a guardar
 * @return eeprom_status_t
 */
eeprom_status_t gpslog_save_record(uint16_t index, const gpslog_record_t *rec);

/**
 * @brief Lee un registro de posición desde la EEPROM.
 *
 * @param index Índice de registro [0 .. GPSLOG_MAX_RECORDS-1]
 * @param rec   Puntero donde se copiarán los datos leídos
 * @return eeprom_status_t
 */
eeprom_status_t gpslog_read_record(uint16_t index, gpslog_record_t *rec);

#endif // GPSLOG_H
