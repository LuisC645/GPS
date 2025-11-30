#include <string.h>
#include <stdlib.h>
#include "gps.h"
#include "hardware/uart.h"
#include "hardware/gpio.h"

// --- CONFIGURACIÓN INTERNA ---
#define GPS_BUFFER_SIZE 256

// Buffer para acumular una línea NMEA
static char     nmea_buffer[GPS_BUFFER_SIZE];
static uint16_t nmea_index = 0;

// Datos actuales del GPS
static gps_data_t current_gps_data = {
    .latitude   = 0.0f,
    .longitude  = 0.0f,
    .has_fix    = false,
    .satellites = 0
};

// --- Funciones internas ---

// Convierte coordenadas NMEA (DDMM.MMMM) a decimal (DD.DDDD)
static float convert_nmea_to_decimal(float nmea_val, char direction) {
    int   degrees = (int)(nmea_val / 100);
    float minutes = nmea_val - (degrees * 100);
    float decimal = degrees + (minutes / 60.0f);

    if (direction == 'S' || direction == 'W') {
        decimal *= -1.0f;
    }
    return decimal;
}

// Parsea una línea $GPGGA y actualiza current_gps_data
static void parse_gpgga(char *line) {
    // Ejemplo:
    // $GPGGA,155045.00,0615.82638,N,07534.18978,W,1,05,2.68,1513.8,M,2.5,M,,*41
    //
    // Índices por comas:
    // 0: $GPGGA
    // 1: Time
    // 2: Lat
    // 3: N/S
    // 4: Lon
    // 5: E/W
    // 6: Fix quality (0=sin fix, 1=GPS, 2=DGPS, etc.)
    // 7: Número de satélites

    char *token;
    int   field_index = 0;

    float temp_lat = 0.0f;
    float temp_lon = 0.0f;
    char  lat_dir  = 'N';
    char  lon_dir  = 'E';
    int   fix_quality = 0;
    int   sats = 0;

    token = strtok(line, ",");
    while (token != NULL) {
        switch (field_index) {
            case 2: temp_lat    = atof(token); break;
            case 3: lat_dir     = token[0];    break;
            case 4: temp_lon    = atof(token); break;
            case 5: lon_dir     = token[0];    break;
            case 6: fix_quality = atoi(token); break;
            case 7: sats        = atoi(token); break;
            default: break;
        }
        token = strtok(NULL, ",");
        field_index++;
    }

    // Actualizar estructura global
    current_gps_data.has_fix    = (fix_quality > 0);
    current_gps_data.satellites = (uint8_t)sats;

    if (current_gps_data.has_fix) {
        current_gps_data.latitude  = convert_nmea_to_decimal(temp_lat, lat_dir);
        current_gps_data.longitude = convert_nmea_to_decimal(temp_lon, lon_dir);
        // Encender LED cuando hay fix
        gpio_put(PIN_GPS_FIX_LED, 1);
    } else {
        // Apagar LED cuando no hay fix
        gpio_put(PIN_GPS_FIX_LED, 0);
    }
}

// --- Funciones públicas ---

void gps_init(void) {
    // 1. Inicializar UART para el GPS
    uart_init(GPS_UART_ID, GPS_BAUD_RATE);
    gpio_set_function(GPS_UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(GPS_UART_RX_PIN, GPIO_FUNC_UART);

    // FIFO activada (ok para este caso)
    uart_set_fifo_enabled(GPS_UART_ID, true);

    // 2. Configurar LED de Fix
    gpio_init(PIN_GPS_FIX_LED);
    gpio_set_dir(PIN_GPS_FIX_LED, GPIO_OUT);
    gpio_put(PIN_GPS_FIX_LED, 0);

    // 3. Limpiar buffer
    nmea_index = 0;
    current_gps_data.latitude   = 0.0f;
    current_gps_data.longitude  = 0.0f;
    current_gps_data.has_fix    = false;
    current_gps_data.satellites = 0;
}

void gps_task(void) {
    // Leer todos los bytes disponibles en la UART
    while (uart_is_readable(GPS_UART_ID)) {
        char c = uart_getc(GPS_UART_ID);

        // Detectar fin de línea
        if (c == '\n' || c == '\r') {
            if (nmea_index > 0) {
                nmea_buffer[nmea_index] = '\0';

                // Solo procesar $GPGGA
                if (strncmp(nmea_buffer, "$GPGGA", 6) == 0) {
                    // Ojo: strtok modifica la cadena, por eso se usa el mismo buffer
                    parse_gpgga(nmea_buffer);
                }
            }
            // Reiniciar índice para la próxima línea
            nmea_index = 0;
        } else {
            // Acumular en el buffer mientras no se llene
            if (nmea_index < (GPS_BUFFER_SIZE - 1)) {
                nmea_buffer[nmea_index++] = c;
            } else {
                // Overflow de línea, reiniciar por seguridad
                nmea_index = 0;
            }
        }
    }
}

gps_data_t gps_get_data(void) {
    return current_gps_data;
}
