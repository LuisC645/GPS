/**
 * @file eeprom.h
 * @brief Driver para memoria EEPROM 24LC128 (16KB) con interfaz I2C
 * @date 2025-11-27
 * 
 * Driver en C puro para control de memoria EEPROM 24LC128 de 16KB (128Kbit)
 * mediante interfaz I2C del Raspberry Pi Pico.
 * 
 * Configuración:
 * - SDA: GP16
 * - SCL: GP17
 * - Dirección I2C: 0x50
 */

#ifndef EEPROM_H
#define EEPROM_H

#include <stdint.h>
#include <stdbool.h>

/* ========== CONFIGURACIÓN DE PINES ========== */

/** Pin SDA para I2C */
#define EEPROM_PIN_SDA          16

/** Pin SCL para I2C */
#define EEPROM_PIN_SCL          17

/** Velocidad del bus I2C en Hz */
#define EEPROM_I2C_FREQ         400000  // 400 kHz

/* ========== CONFIGURACIÓN DE MEMORIA ========== */

/** Dirección I2C de la EEPROM (A0=A1=A2=0) */
#define EEPROM_I2C_ADDRESS      0x50

/** Tamaño total de la memoria en bytes */
#define EEPROM_SIZE             16384   // 16KB = 128Kbits

/** Tamaño de página para escritura */
#define EEPROM_PAGE_SIZE        64      // 64 bytes por página

/** Número total de páginas */
#define EEPROM_NUM_PAGES        (EEPROM_SIZE / EEPROM_PAGE_SIZE)  // 256 páginas

/** Tiempo máximo de ciclo de escritura en ms */
#define EEPROM_WRITE_CYCLE_MS   5

/* ========== CÓDIGOS DE ERROR ========== */

typedef enum {
    EEPROM_OK = 0,              /**< Operación exitosa */
    EEPROM_ERROR_I2C,           /**< Error de comunicación I2C */
    EEPROM_ERROR_TIMEOUT,       /**< Timeout esperando respuesta */
    EEPROM_ERROR_ADDRESS,       /**< Dirección fuera de rango */
    EEPROM_ERROR_SIZE,          /**< Tamaño de datos inválido */
    EEPROM_ERROR_BUSY           /**< EEPROM ocupada */
} eeprom_status_t;

/* ========== FUNCIONES PÚBLICAS ========== */

/**
 * @brief Inicializa el driver de EEPROM y la interfaz I2C
 * @return Estado de la operación
 * @note Configura I2C0 en GP16 (SDA) y GP17 (SCL) a 400 kHz
 */
eeprom_status_t eeprom_init(void);

/**
 * @brief Escribe un byte en una dirección específica de la EEPROM
 * @param address Dirección de memoria (0 a 16383)
 * @param data Byte a escribir
 * @return Estado de la operación
 * @note Tiempo de escritura: ~5ms
 */
eeprom_status_t eeprom_write_byte(uint16_t address, uint8_t data);

/**
 * @brief Lee un byte desde una dirección específica de la EEPROM
 * @param address Dirección de memoria (0 a 16383)
 * @param data Puntero donde almacenar el byte leído
 * @return Estado de la operación
 */
eeprom_status_t eeprom_read_byte(uint16_t address, uint8_t *data);

/**
 * @brief Escribe múltiples bytes en la EEPROM (escritura de página optimizada)
 * @param address Dirección inicial de memoria
 * @param data Puntero al buffer de datos a escribir
 * @param length Cantidad de bytes a escribir
 * @return Estado de la operación
 * @note Si cruza límites de página, se divide automáticamente en múltiples escrituras
 * @note Cada página requiere ~5ms de write cycle time
 */
eeprom_status_t eeprom_write_bytes(uint16_t address, const uint8_t *data, uint16_t length);

/**
 * @brief Lee múltiples bytes desde la EEPROM (lectura secuencial)
 * @param address Dirección inicial de memoria
 * @param data Puntero al buffer donde almacenar los datos
 * @param length Cantidad de bytes a leer
 * @return Estado de la operación
 */
eeprom_status_t eeprom_read_bytes(uint16_t address, uint8_t *data, uint16_t length);

/**
 * @brief Escribe una página completa (64 bytes) en la EEPROM
 * @param page_num Número de página (0 a 255)
 * @param data Puntero al buffer de 64 bytes a escribir
 * @return Estado de la operación
 * @warning El buffer debe contener exactamente 64 bytes
 */
eeprom_status_t eeprom_write_page(uint8_t page_num, const uint8_t *data);

/**
 * @brief Lee una página completa (64 bytes) desde la EEPROM
 * @param page_num Número de página (0 a 255)
 * @param data Puntero al buffer donde almacenar los 64 bytes
 * @return Estado de la operación
 */
eeprom_status_t eeprom_read_page(uint8_t page_num, uint8_t *data);

/**
 * @brief Borra toda la memoria EEPROM (escribe 0xFF en todas las posiciones)
 * @return Estado de la operación
 * @note Esta operación puede tardar varios segundos (~1.3 segundos)
 */
eeprom_status_t eeprom_erase_all(void);

/**
 * @brief Verifica si la EEPROM está lista (no ocupada en un ciclo de escritura)
 * @return true si está lista, false si está ocupada
 * @note Utiliza ACK polling para verificar disponibilidad
 */
bool eeprom_is_ready(void);

/**
 * @brief Espera hasta que la EEPROM complete el ciclo de escritura
 * @param timeout_ms Tiempo máximo de espera en ms (0 = sin timeout)
 * @return Estado de la operación
 */
eeprom_status_t eeprom_wait_ready(uint32_t timeout_ms);

#endif /* EEPROM_H */
