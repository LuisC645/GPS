#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#include "pico/stdlib.h"

#include "lib/gps/gps.h"
#include "lib/eeprom/eeprom.h"
#include "lib/gpslog/gpslog.h"
#include "lib/led/led.h"
#include "lib/utils/tracker_utils.h"

#define CMD_BUF_LEN 64

// ----- Estado de logs en EEPROM (buffer circular) -----
static uint16_t log_head  = 0;   // siguiente índice de escritura
static uint16_t log_count = 0;   // registros válidos (<= GPSLOG_MAX_RECORDS)

// Tiempo acumulado con FIX (para STATUS) – en segundos
static uint32_t fix_seconds_total = 0;

// Consola: requiere START para aceptar comandos
static bool terminal_active = false;

// Último estado de GPS para STATUS y para los logs
static gps_data_t last_gps_snapshot = {0};

// -----------------------------------------------------------------------------
// Comandos
// -----------------------------------------------------------------------------
static void cmd_handle_start(void) {
    terminal_active = true;
    printf("\n[CONSOLE] START\n");
    printf("Comandos:\n");
    printf("  FETCH N  - Ultimas N posiciones (KML)\n");
    printf("  STATUS   - Estado del sistema\n");
    printf("  CLEAN    - Borrar registros\n");
    printf("  BAT      - Bateria\n");
    printf("  STOP     - Cerrar sesion\n\n");
}

static void cmd_handle_stop(void) {
    terminal_active = false;
    printf("[CONSOLE] STOP. Use START para reabrir.\n\n");
}

static void cmd_handle_fetch(int n) {
    if (n <= 0 || log_count == 0) {
        printf("[FETCH] No hay registros suficientes.\n\n");
        return;
    }
    if (n > log_count) n = log_count;

    uint16_t start_idx = (log_head + GPSLOG_MAX_RECORDS - (uint16_t)n) % GPSLOG_MAX_RECORDS;

    printf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    printf("<kml xmlns=\"http://www.opengis.net/kml/2.2\">\n");
    printf("<Document>\n");
    printf("  <name>Ultimas %d posiciones</name>\n", n);

    for (int i = 0; i < n; i++) {
        uint16_t idx = (start_idx + (uint16_t)i) % GPSLOG_MAX_RECORDS;

        gpslog_record_t rec;
        eeprom_status_t st = gpslog_read_record(idx, &rec);
        if (st != EEPROM_OK || !rec.has_fix) continue;

        printf("  <Placemark>\n");
        printf("    <name>Pos %d</name>\n", i + 1);
        printf("    <Point>\n");
        printf("      <coordinates>%.6f,%.6f,0</coordinates>\n",
               rec.longitude, rec.latitude);
        printf("    </Point>\n");
        printf("  </Placemark>\n");
    }

    printf("</Document>\n");
    printf("</kml>\n\n");
}

static void cmd_handle_status(void) {
    printf("[STATUS]\n");
    printf("  GPS:      %s\n", last_gps_snapshot.has_fix ? "ENGANCHADO" : "NO ENGANCHADO");
    printf("  Sats:     %u\n",  last_gps_snapshot.satellites);
    printf("  T.fix:    %lus\n", (unsigned long)fix_seconds_total);
    printf("  Registros:%u / %u\n\n",
           (unsigned)log_count, (unsigned)GPSLOG_MAX_RECORDS);
}

static void cmd_handle_clean(void) {
    gpslog_clear_region(&log_head, &log_count);
    printf("[CLEAN] Registros borrados.\n\n");
}

static void cmd_handle_bat(void) {
    uint16_t mv  = led_read_battery_mv();
    uint8_t  pct = battery_mv_to_percent(mv);

    led_update_battery_status();  // refresca color

    printf("[BAT]\n");
    printf("  Voltaje: %u mV\n", mv);
    printf("  Carga:   %u %%\n\n", pct);
}

// -----------------------------------------------------------------------------
// Parser de comandos
// -----------------------------------------------------------------------------
static void process_command_line(char *line) {
    while (*line == ' ' || *line == '\t') line++;
    if (*line == '\0') return;

    // mayúsculas
    for (char *p = line; *p; ++p)
        if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 'a' + 'A');

    // START se atiende siempre
    if (strncmp(line, "START", 5) == 0) {
        cmd_handle_start();
        return;
    }

    if (!terminal_active) return;

    if (strncmp(line, "STOP", 4) == 0) {
        cmd_handle_stop();
        return;
    }

    if (strncmp(line, "FETCH", 5) == 0) {
        int N = 0;
        char *p = line + 5;
        while (*p == ' ' || *p == '\t') p++;
        if (*p) N = atoi(p);
        cmd_handle_fetch(N);
        return;
    }

    if (strcmp(line, "STATUS") == 0) {
        cmd_handle_status();
        return;
    }

    if (strcmp(line, "CLEAN") == 0) {
        cmd_handle_clean();
        return;
    }

    if (strcmp(line, "BAT") == 0) {
        cmd_handle_bat();
        return;
    }

    printf("[CONSOLE] Comando desconocido: '%s'\n\n", line);
}

// Lee caracteres de la consola USB y arma líneas
static void console_poll(void) {
    static char   cmd_buf[CMD_BUF_LEN];
    static size_t cmd_idx = 0;

    int ch;
    while ((ch = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT) {
        if (ch == '\r' || ch == '\n') {
            cmd_buf[cmd_idx] = '\0';
            if (cmd_idx > 0) process_command_line(cmd_buf);
            cmd_idx = 0;
        } else if (cmd_idx < CMD_BUF_LEN - 1) {
            cmd_buf[cmd_idx++] = (char)ch;
        }
    }
}

// -----------------------------------------------------------------------------
// main
// -----------------------------------------------------------------------------
int main(void) {
    stdio_init_all();
    sleep_ms(2000);

    tracker_print_menu();

    led_init();  // LED + ADC VSYS

    eeprom_status_t est = eeprom_init();
    if (est != EEPROM_OK) {
        printf("ERROR: eeprom_init() = %d\n", est);
        while (1) sleep_ms(1000);
    }

    gpslog_clear_region(&log_head, &log_count);
    gps_init();

    // Timers independientes
    uint32_t last_fix_ms  = 0;   // para T.fix (1 s)
    uint32_t last_log_ms  = 0;   // para guardar en EEPROM (5 s)
    uint32_t last_batt_ms = 0;   // para LED de batería (5 s)

    while (true) {
        gps_task();     // IRQ UART + polling
        console_poll(); // consola por polling

        uint32_t now_ms = to_ms_since_boot(get_absolute_time());

        // === 1) Actualizar estado GPS y T.fix cada 1 s ===
        if (now_ms - last_fix_ms >= 1000) {
            last_fix_ms = now_ms;

            gps_data_t gd = gps_get_data();
            last_gps_snapshot = gd;

            if (gd.has_fix) {
                fix_seconds_total++;   // T.fix suma de a 1 s reales
            }
        }

        // === 2) Guardar en EEPROM cada 5 s si hay FIX ===
        if (now_ms - last_log_ms >= 5000) {   // 5000 ms = 5 s
            last_log_ms = now_ms;

            gps_data_t gd = last_gps_snapshot;  // usamos el último estado conocido
            if (gd.has_fix) {
                gpslog_record_t rec;
                rec.latitude   = gd.latitude;
                rec.longitude  = gd.longitude;
                rec.has_fix    = gd.has_fix;
                rec.satellites = gd.satellites;
                rec.reserved   = 0xFFFF;

                // buffer circular
                eeprom_status_t wr = gpslog_save_record(log_head, &rec);
                if (wr == EEPROM_OK) {
                    log_head = (uint16_t)((log_head + 1) % GPSLOG_MAX_RECORDS);
                    if (log_count < GPSLOG_MAX_RECORDS) log_count++;
                }
            }
        }

        // === 3) Actualizar LED de batería cada 5 s (silencioso) ===
        if (now_ms - last_batt_ms >= 5000) {
            last_batt_ms = now_ms;
            led_update_battery_status();
        }

        sleep_ms(5);
    }

    return 0;
}
