#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "gps.h"
#include "hardware/uart.h"
#include "hardware/irq.h"

// --- VARIABLES PRIVADAS ---
#define BUFFER_SIZE 256

// Buffer circular para recepción
static char rx_buffer[BUFFER_SIZE];
static volatile uint16_t rx_index = 0;
static volatile bool line_ready = false;

// Datos del GPS
static gps_data_t current_gps_data = {0.0f, 0.0f, false, 0};

// --- PARSER NMEA SIMPLIFICADO ---
// Convierte coordenadas NMEA (DDMM.MMMM) a Decimal (DD.DDDD)
float convert_nmea_to_decimal(float nmea_val, char direction) {
    int degrees = (int)(nmea_val / 100);
    float minutes = nmea_val - (degrees * 100);
    float decimal = degrees + (minutes / 60.0f);
    
    if (direction == 'S' || direction == 'W') {
        decimal *= -1.0f;
    }
    return decimal;
}

// Analiza una línea $GPGGA
void parse_gpgga(char *line) {
    // Ejemplo: $GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47
    // Índices por comas: 
    // 0:ID, 1:Time, 2:Lat, 3:N/S, 4:Lon, 5:E/W, 6:Fix(0=Inv, 1=GPS), 7:Sats
    
    char *token;
    int field_index = 0;
    
    // Variables temporales
    float temp_lat = 0.0, temp_lon = 0.0;
    char lat_dir = 'N', lon_dir = 'E';
    int fix_quality = 0;
    int sats = 0;

    // Usamos strtok para dividir por comas
    token = strtok(line, ",");
    
    while (token != NULL) {
        switch (field_index) {
            case 2: temp_lat = atof(token); break;
            case 3: lat_dir = token[0]; break;
            case 4: temp_lon = atof(token); break;
            case 5: lon_dir = token[0]; break;
            case 6: fix_quality = atoi(token); break;
            case 7: sats = atoi(token); break;
        }
        token = strtok(NULL, ",");
        field_index++;
    }

    // Actualizar estructura global
    current_gps_data.has_fix = (fix_quality > 0);
    current_gps_data.satellites = sats;

    if (current_gps_data.has_fix) {
        current_gps_data.latitude = convert_nmea_to_decimal(temp_lat, lat_dir);
        current_gps_data.longitude = convert_nmea_to_decimal(temp_lon, lon_dir);
        
        // ENCENDER LED (Fix conseguido)
        gpio_put(PIN_GPS_FIX_LED, 1);
    } else {
        // APAGAR LED (Sin Fix)
        gpio_put(PIN_GPS_FIX_LED, 0);
    }
}

// --- INTERRUPCIÓN UART (Recepción) ---
void on_uart_rx() {
    while (uart_is_readable(GPS_UART_ID)) {
        char ch = uart_getc(GPS_UART_ID);
        
        // Si ya hay una línea esperando ser procesada, descartamos hasta que se libere
        if (line_ready) return; 

        if (ch == '\n' || ch == '\r') {
            rx_buffer[rx_index] = '\0'; // Terminar string
            if (rx_index > 0) { // Solo si recibimos algo
                line_ready = true; // Bandera para el Polling loop
            }
            rx_index = 0; // Reiniciar índice
        } else {
            if (rx_index < BUFFER_SIZE - 1) {
                rx_buffer[rx_index++] = ch;
            }
        }
    }
}

// --- FUNCIONES PÚBLICAS ---

void gps_init(void) {
    // 1. Configurar UART
    uart_init(GPS_UART_ID, GPS_BAUD_RATE);
    gpio_set_function(GPS_UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(GPS_UART_RX_PIN, GPIO_FUNC_UART);

    // 2. Configurar Interrupción RX
    // Desactivar FIFO para recibir byte a byte inmediatamente (opcional pero recomendado aquí)
    uart_set_fifo_enabled(GPS_UART_ID, false);
    
    int uart_irq = (GPS_UART_ID == uart0) ? UART0_IRQ : UART1_IRQ;
    irq_set_exclusive_handler(uart_irq, on_uart_rx);
    irq_set_enabled(uart_irq, true);
    uart_set_irq_enables(GPS_UART_ID, true, false);

    // 3. Configurar LED de Estado
    gpio_init(PIN_GPS_FIX_LED);
    gpio_set_dir(PIN_GPS_FIX_LED, GPIO_OUT);
    gpio_put(PIN_GPS_FIX_LED, 0); // Empieza apagado
}

void gps_task(void) {
    if (line_ready) {
        // Procesamos la línea capturada por la interrupción
        // Buscamos solo líneas $GPGGA (Global Positioning System Fix Data)
        if (strncmp(rx_buffer, "$GPGGA", 6) == 0) {
            parse_gpgga(rx_buffer);
        }
        
        // Limpiamos bandera para permitir nueva recepción
        line_ready = false; 
    }
}

gps_data_t gps_get_data(void) {
    return current_gps_data;
}