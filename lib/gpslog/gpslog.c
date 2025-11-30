#include <string.h>
#include "lib/gpslog/gpslog.h"

eeprom_status_t gpslog_save_record(uint16_t index, const gpslog_record_t *rec) {
    if (rec == NULL) {
        return EEPROM_ERROR_SIZE;
    }

    if (index >= GPSLOG_MAX_RECORDS) {
        return EEPROM_ERROR_ADDRESS;
    }

    uint16_t addr = gpslog_address_for_index(index);

    return eeprom_write_block(addr,
                              (const uint8_t *)rec,
                              GPSLOG_RECORD_SIZE);
}

eeprom_status_t gpslog_read_record(uint16_t index, gpslog_record_t *rec) {
    if (rec == NULL) {
        return EEPROM_ERROR_SIZE;
    }

    if (index >= GPSLOG_MAX_RECORDS) {
        return EEPROM_ERROR_ADDRESS;
    }

    uint16_t addr = gpslog_address_for_index(index);

    return eeprom_read_block(addr,
                             (uint8_t *)rec,
                             GPSLOG_RECORD_SIZE);
}
