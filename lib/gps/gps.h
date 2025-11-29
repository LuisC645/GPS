#ifndef GPS_H
#define GPS_H

#include "pico/stdlib.h"

// --- CONFIGURACIÓN DE PINES ---
#define GPS_UART_ID     uart1
#define GPS_UART_TX_PIN 1
#define GPS_UART_RX_PIN 0
#define GPS_BAUD_RATE   9600

// LED indicador de enganche (Fix)
#define PIN_GPS_FIX_LED 20

// Estructura para almacenar los datos procesados
typedef struct {
    float latitude;  // Formato Decimal
    float longitude; // Formato Decimal
    bool has_fix;    // true = Enganchado, false = Buscando
    uint8_t satellites;
} gps_data_t;

/**
 * @brief Inicializa la UART1 y la interrupción de recepción.
 * Configura también el pin del LED de estado.
 */
void gps_init(void);

/**
 * @brief Tarea principal (Polling).
 * Revisa si ha llegado una trama NMEA completa y la procesa.
 * Controla automáticamente el LED de Fix.
 */
void gps_task(void);

/**
 * @brief Obtiene la última posición válida conocida.
 */
gps_data_t gps_get_data(void);

#endif // GPS_DRIVER_H