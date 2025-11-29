/**
 * @file eeprom.c
 * @brief Implementación del driver para memoria EEPROM 24LC128
 * @date 2025-11-27
 */

#include "eeprom.h"
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include <string.h>

/* ========== CONFIGURACIÓN INTERNA ========== */

/** Instancia I2C utilizada (I2C0) */
#define EEPROM_I2C_INST         i2c0

/** Timeout para operaciones I2C en microsegundos */
#define EEPROM_I2C_TIMEOUT_US   100000  // 100ms

/* ========== FUNCIONES PRIVADAS ========== */

/**
 * @brief Función auxiliar para escritura I2C con dirección de 16 bits
 * @param mem_addr Dirección de memoria (16 bits)
 * @param data Datos a escribir
 * @param length Longitud de datos
 * @return Estado de la operación
 */
static eeprom_status_t eeprom_i2c_write(uint16_t mem_addr, const uint8_t *data, uint16_t length)
{
    uint8_t buffer[EEPROM_PAGE_SIZE + 2];  // 2 bytes de dirección + datos
    
    /* Validar longitud */
    if (length > EEPROM_PAGE_SIZE) {
        return EEPROM_ERROR_SIZE;
    }
    
    /* Preparar buffer: [addr_hi][addr_lo][data...] */
    buffer[0] = (uint8_t)(mem_addr >> 8);    // Byte alto de dirección
    buffer[1] = (uint8_t)(mem_addr & 0xFF);  // Byte bajo de dirección
    memcpy(&buffer[2], data, length);
    
    /* Transmitir por I2C */
    int result = i2c_write_blocking(EEPROM_I2C_INST, 
                                    EEPROM_I2C_ADDRESS, 
                                    buffer, 
                                    length + 2, 
                                    false);
    
    if (result == PICO_ERROR_GENERIC || result == PICO_ERROR_TIMEOUT) {
        return EEPROM_ERROR_I2C;
    }
    
    return EEPROM_OK;
}

/**
 * @brief Función auxiliar para lectura I2C con dirección de 16 bits
 * @param mem_addr Dirección de memoria (16 bits)
 * @param data Buffer donde almacenar datos leídos
 * @param length Cantidad de bytes a leer
 * @return Estado de la operación
 */
static eeprom_status_t eeprom_i2c_read(uint16_t mem_addr, uint8_t *data, uint16_t length)
{
    uint8_t addr_buffer[2];
    
    /* Preparar dirección de memoria */
    addr_buffer[0] = (uint8_t)(mem_addr >> 8);    // Byte alto
    addr_buffer[1] = (uint8_t)(mem_addr & 0xFF);  // Byte bajo
    
    /* Fase 1: Enviar dirección de memoria (con nostop=true) */
    int result = i2c_write_blocking(EEPROM_I2C_INST, 
                                    EEPROM_I2C_ADDRESS, 
                                    addr_buffer, 
                                    2, 
                                    true);  // nostop=true para repeated start
    
    if (result == PICO_ERROR_GENERIC || result == PICO_ERROR_TIMEOUT) {
        return EEPROM_ERROR_I2C;
    }
    
    /* Fase 2: Leer datos */
    result = i2c_read_blocking(EEPROM_I2C_INST, 
                               EEPROM_I2C_ADDRESS, 
                               data, 
                               length, 
                               false);
    
    if (result == PICO_ERROR_GENERIC || result == PICO_ERROR_TIMEOUT) {
        return EEPROM_ERROR_I2C;
    }
    
    return EEPROM_OK;
}

/* ========== FUNCIONES PÚBLICAS ========== */

eeprom_status_t eeprom_init(void)
{
    /* Inicializar I2C0 a 400 kHz */
    i2c_init(EEPROM_I2C_INST, EEPROM_I2C_FREQ);
    
    /* Configurar pines GPIO para función I2C */
    gpio_set_function(EEPROM_PIN_SDA, GPIO_FUNC_I2C);
    gpio_set_function(EEPROM_PIN_SCL, GPIO_FUNC_I2C);
    
    /* Habilitar pull-ups internos (recomendado tener externos también) */
    gpio_pull_up(EEPROM_PIN_SDA);
    gpio_pull_up(EEPROM_PIN_SCL);
    
    /* Pequeño delay para estabilización */
    sleep_ms(10);
    
    /* Verificar presencia de EEPROM mediante ACK polling */
    if (!eeprom_is_ready()) {
        return EEPROM_ERROR_I2C;
    }
    
    return EEPROM_OK;
}

eeprom_status_t eeprom_write_byte(uint16_t address, uint8_t data)
{
    /* Validar dirección */
    if (address >= EEPROM_SIZE) {
        return EEPROM_ERROR_ADDRESS;
    }
    
    /* Escribir byte */
    eeprom_status_t status = eeprom_i2c_write(address, &data, 1);
    if (status != EEPROM_OK) {
        return status;
    }
    
    /* Esperar ciclo de escritura (~5ms) */
    return eeprom_wait_ready(10);
}

eeprom_status_t eeprom_read_byte(uint16_t address, uint8_t *data)
{
    /* Validar parámetros */
    if (address >= EEPROM_SIZE) {
        return EEPROM_ERROR_ADDRESS;
    }
    
    if (data == NULL) {
        return EEPROM_ERROR_SIZE;
    }
    
    /* Leer byte */
    return eeprom_i2c_read(address, data, 1);
}

eeprom_status_t eeprom_write_bytes(uint16_t address, const uint8_t *data, uint16_t length)
{
    /* Validar parámetros */
    if (address + length > EEPROM_SIZE) {
        return EEPROM_ERROR_ADDRESS;
    }
    
    if (data == NULL || length == 0) {
        return EEPROM_ERROR_SIZE;
    }
    
    uint16_t bytes_written = 0;
    
    /* Escribir respetando límites de página */
    while (bytes_written < length) {
        /* Calcular bytes hasta el final de la página actual */
        uint16_t current_addr = address + bytes_written;
        uint16_t page_offset = current_addr % EEPROM_PAGE_SIZE;
        uint16_t bytes_to_write = EEPROM_PAGE_SIZE - page_offset;
        
        /* Limitar a los bytes restantes */
        if (bytes_to_write > (length - bytes_written)) {
            bytes_to_write = length - bytes_written;
        }
        
        /* Escribir chunk actual */
        eeprom_status_t status = eeprom_i2c_write(current_addr, 
                                                   &data[bytes_written], 
                                                   bytes_to_write);
        if (status != EEPROM_OK) {
            return status;
        }
        
        /* Esperar ciclo de escritura */
        status = eeprom_wait_ready(10);
        if (status != EEPROM_OK) {
            return status;
        }
        
        bytes_written += bytes_to_write;
    }
    
    return EEPROM_OK;
}

eeprom_status_t eeprom_read_bytes(uint16_t address, uint8_t *data, uint16_t length)
{
    /* Validar parámetros */
    if (address + length > EEPROM_SIZE) {
        return EEPROM_ERROR_ADDRESS;
    }
    
    if (data == NULL || length == 0) {
        return EEPROM_ERROR_SIZE;
    }
    
    /* Leer datos (la lectura secuencial no tiene límites de página) */
    return eeprom_i2c_read(address, data, length);
}

eeprom_status_t eeprom_write_page(uint8_t page_num, const uint8_t *data)
{
    /* Validar parámetros */
    if (page_num >= EEPROM_NUM_PAGES) {
        return EEPROM_ERROR_ADDRESS;
    }
    
    if (data == NULL) {
        return EEPROM_ERROR_SIZE;
    }
    
    /* Calcular dirección base de la página */
    uint16_t address = (uint16_t)page_num * EEPROM_PAGE_SIZE;
    
    /* Escribir página completa */
    eeprom_status_t status = eeprom_i2c_write(address, data, EEPROM_PAGE_SIZE);
    if (status != EEPROM_OK) {
        return status;
    }
    
    /* Esperar ciclo de escritura */
    return eeprom_wait_ready(10);
}

eeprom_status_t eeprom_read_page(uint8_t page_num, uint8_t *data)
{
    /* Validar parámetros */
    if (page_num >= EEPROM_NUM_PAGES) {
        return EEPROM_ERROR_ADDRESS;
    }
    
    if (data == NULL) {
        return EEPROM_ERROR_SIZE;
    }
    
    /* Calcular dirección base de la página */
    uint16_t address = (uint16_t)page_num * EEPROM_PAGE_SIZE;
    
    /* Leer página completa */
    return eeprom_i2c_read(address, data, EEPROM_PAGE_SIZE);
}

eeprom_status_t eeprom_erase_all(void)
{
    uint8_t erase_buffer[EEPROM_PAGE_SIZE];
    memset(erase_buffer, 0xFF, EEPROM_PAGE_SIZE);
    
    /* Borrar página por página */
    for (uint16_t page = 0; page < EEPROM_NUM_PAGES; page++) {
        eeprom_status_t status = eeprom_write_page(page, erase_buffer);
        if (status != EEPROM_OK) {
            return status;
        }
    }
    
    return EEPROM_OK;
}

bool eeprom_is_ready(void)
{
    uint8_t dummy = 0;
    
    /* ACK polling: intentar escribir 0 bytes */
    int result = i2c_write_blocking(EEPROM_I2C_INST, 
                                    EEPROM_I2C_ADDRESS, 
                                    &dummy, 
                                    0, 
                                    false);
    
    /* Si result >= 0, el dispositivo respondió con ACK */
    return (result >= 0);
}

eeprom_status_t eeprom_wait_ready(uint32_t timeout_ms)
{
    uint32_t start_time = to_ms_since_boot(get_absolute_time());
    
    while (!eeprom_is_ready()) {
        /* Verificar timeout */
        if (timeout_ms > 0) {
            uint32_t elapsed = to_ms_since_boot(get_absolute_time()) - start_time;
            if (elapsed >= timeout_ms) {
                return EEPROM_ERROR_TIMEOUT;
            }
        }
        
        sleep_ms(1);
    }
    
    return EEPROM_OK;
}
