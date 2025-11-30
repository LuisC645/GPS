#ifndef EEPROM_H
#define EEPROM_H

#include <stdint.h>
#include <stdbool.h>

/**
 * Driver sencillo para EEPROM 24LC128 (16 KB) con I2C.
 *
 * Hardware asumido:
 *  - EEPROM en I2C0, dirección 0x50 (A0=A1=A2=0).
 *  - SDA: GP16
 *  - SCL: GP17
 */

#define EEPROM_I2C_ADDR      0x50      // 7-bit
#define EEPROM_I2C_SDA_PIN   16
#define EEPROM_I2C_SCL_PIN   17
#define EEPROM_I2C_BAUD      400000    // 400 kHz

#define EEPROM_SIZE_BYTES    16384     // 16 KB = 128 kbit
#define EEPROM_PAGE_SIZE     64        // 64 bytes por página
#define EEPROM_WRITE_DELAY_MS 5        // tiempo típico de escritura

typedef enum {
    EEPROM_OK = 0,
    EEPROM_ERROR_I2C,
    EEPROM_ERROR_ADDRESS,
    EEPROM_ERROR_SIZE
} eeprom_status_t;

/**
 * @brief Inicializa I2C0 y deja lista la EEPROM.
 */
eeprom_status_t eeprom_init(void);

/**
 * @brief Escribe un byte en una dirección.
 */
eeprom_status_t eeprom_write_byte(uint16_t addr, uint8_t value);

/**
 * @brief Lee un byte desde una dirección.
 */
eeprom_status_t eeprom_read_byte(uint16_t addr, uint8_t *value);

/**
 * @brief Escribe un bloque de bytes (maneja límites de página).
 * @note length puede ser cualquier valor, mientras no se pase del tamaño.
 */
eeprom_status_t eeprom_write_block(uint16_t addr, const uint8_t *data, uint16_t length);

/**
 * @brief Lee un bloque de bytes desde la EEPROM.
 */
eeprom_status_t eeprom_read_block(uint16_t addr, uint8_t *data, uint16_t length);

#endif // EEPROM_H
