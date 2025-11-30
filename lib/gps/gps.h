#ifndef GPS_H
#define GPS_H

#include <stdbool.h>
#include <stdint.h>
#include "pico/stdlib.h"

// --- CONFIGURACIÓN DE PINES Y UART GPS ---
#define GPS_UART_ID     uart1
#define GPS_UART_TX_PIN 4      // Pico TX  -> RX del GPS
#define GPS_UART_RX_PIN 5      // Pico RX  -> TX del GPS
#define GPS_BAUD_RATE   9600

// LED indicador de enganche (Fix)
#define PIN_GPS_FIX_LED 20

// Estructura para almacenar los datos procesados
typedef struct {
    float    latitude;    // Formato decimal
    float    longitude;   // Formato decimal
    bool     has_fix;     // true = Enganchado, false = sin fix
    uint8_t  satellites;  // Número de satélites
} gps_data_t;

/**
 * @brief Inicializa UART1 y el LED de estado del GPS.
 * Debe llamarse una sola vez al inicio.
 */
void gps_init(void);

/**
 * @brief Tarea principal del GPS (polling).
 * Debe llamarse frecuentemente en el loop principal.
 * Lee bytes de la UART, arma líneas NMEA y parsea $GPGGA.
 */
void gps_task(void);

/**
 * @brief Obtiene la última posición válida conocida.
 * @return gps_data_t con lat, lon, has_fix y satélites.
 */
gps_data_t gps_get_data(void);

#endif // GPS_H
