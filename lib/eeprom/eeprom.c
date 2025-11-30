#include "lib/eeprom/eeprom.h"
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include <string.h>

// Usamos I2C0
#define EEPROM_I2C_INST i2c0

// --- Función interna: setear puntero de dirección interno (word address) ---
static eeprom_status_t eeprom_set_address(uint16_t addr) {
    uint8_t buf[2];

    if (addr >= EEPROM_SIZE_BYTES) {
        return EEPROM_ERROR_ADDRESS;
    }

    buf[0] = (uint8_t)(addr >> 8);   // high byte
    buf[1] = (uint8_t)(addr & 0xFF); // low byte

    int ret = i2c_write_blocking(EEPROM_I2C_INST,
                                 EEPROM_I2C_ADDR,
                                 buf,
                                 2,
                                 false); // STOP normal

    if (ret < 0) {
        return EEPROM_ERROR_I2C;
    }

    return EEPROM_OK;
}

// --- Función interna: escribir máx 1 página, sin cruzar límite ---
//  (addr ya se validó y length es <= página disponible)
static eeprom_status_t eeprom_write_page_chunk(uint16_t addr,
                                               const uint8_t *data,
                                               uint16_t length) {
    uint8_t buf[2 + EEPROM_PAGE_SIZE];

    if (addr >= EEPROM_SIZE_BYTES || (addr + length) > EEPROM_SIZE_BYTES) {
        return EEPROM_ERROR_ADDRESS;
    }

    if (length == 0 || length > EEPROM_PAGE_SIZE) {
        return EEPROM_ERROR_SIZE;
    }

    buf[0] = (uint8_t)(addr >> 8);
    buf[1] = (uint8_t)(addr & 0xFF);
    memcpy(&buf[2], data, length);

    int ret = i2c_write_blocking(EEPROM_I2C_INST,
                                 EEPROM_I2C_ADDR,
                                 buf,
                                 length + 2,
                                 false); // STOP

    if (ret < 0) {
        return EEPROM_ERROR_I2C;
    }

    // esperar a que complete el ciclo interno de escritura
    sleep_ms(EEPROM_WRITE_DELAY_MS);

    return EEPROM_OK;
}

// --- API pública ---

eeprom_status_t eeprom_init(void) {
    // Inicializar I2C0
    i2c_init(EEPROM_I2C_INST, EEPROM_I2C_BAUD);

    // Configurar pines SDA/SCL
    gpio_set_function(EEPROM_I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(EEPROM_I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(EEPROM_I2C_SDA_PIN);
    gpio_pull_up(EEPROM_I2C_SCL_PIN);

    sleep_ms(10); // pequeño delay de estabilidad

    // Intento simple de comunicación: escribir dirección 0 (sin datos)
    uint8_t dummy[2] = {0x00, 0x00};
    int ret = i2c_write_blocking(EEPROM_I2C_INST,
                                 EEPROM_I2C_ADDR,
                                 dummy,
                                 2,
                                 false);
    if (ret < 0) {
        return EEPROM_ERROR_I2C;
    }

    return EEPROM_OK;
}

eeprom_status_t eeprom_write_byte(uint16_t addr, uint8_t value) {
    return eeprom_write_page_chunk(addr, &value, 1);
}

eeprom_status_t eeprom_read_byte(uint16_t addr, uint8_t *value) {
    if (value == NULL) {
        return EEPROM_ERROR_SIZE;
    }

    eeprom_status_t st = eeprom_set_address(addr);
    if (st != EEPROM_OK) {
        return st;
    }

    int ret = i2c_read_blocking(EEPROM_I2C_INST,
                                EEPROM_I2C_ADDR,
                                value,
                                1,
                                false); // STOP

    if (ret < 0) {
        return EEPROM_ERROR_I2C;
    }

    return EEPROM_OK;
}

eeprom_status_t eeprom_write_block(uint16_t addr,
                                   const uint8_t *data,
                                   uint16_t length) {
    if (data == NULL || length == 0) {
        return EEPROM_ERROR_SIZE;
    }

    if (addr >= EEPROM_SIZE_BYTES || (addr + length) > EEPROM_SIZE_BYTES) {
        return EEPROM_ERROR_ADDRESS;
    }

    uint16_t remaining = length;
    uint16_t current_addr = addr;
    const uint8_t *p = data;

    while (remaining > 0) {
        // bytes que quedan en la página actual
        uint16_t page_offset = current_addr % EEPROM_PAGE_SIZE;
        uint16_t page_space  = EEPROM_PAGE_SIZE - page_offset;
        uint16_t chunk       = (remaining < page_space) ? remaining : page_space;

        eeprom_status_t st = eeprom_write_page_chunk(current_addr, p, chunk);
        if (st != EEPROM_OK) {
            return st;
        }

        current_addr += chunk;
        p            += chunk;
        remaining    -= chunk;
    }

    return EEPROM_OK;
}

eeprom_status_t eeprom_read_block(uint16_t addr,
                                  uint8_t *data,
                                  uint16_t length) {
    if (data == NULL || length == 0) {
        return EEPROM_ERROR_SIZE;
    }

    if (addr >= EEPROM_SIZE_BYTES || (addr + length) > EEPROM_SIZE_BYTES) {
        return EEPROM_ERROR_ADDRESS;
    }

    eeprom_status_t st = eeprom_set_address(addr);
    if (st != EEPROM_OK) {
        return st;
    }

    int ret = i2c_read_blocking(EEPROM_I2C_INST,
                                EEPROM_I2C_ADDR,
                                data,
                                length,
                                false); // STOP

    if (ret < 0) {
        return EEPROM_ERROR_I2C;
    }

    return EEPROM_OK;
}
