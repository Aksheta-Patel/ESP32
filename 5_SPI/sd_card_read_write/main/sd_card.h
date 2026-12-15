#ifndef SD_CARD_H
#define SD_CARD_H

#include "esp_err.h"

// Initialize SD card
esp_err_t sd_card_init(void);

// Write data to a particular sector
esp_err_t sd_card_write(void);

// Read data from the same sector
esp_err_t sd_card_read(void);

// Release SD card resources
void sd_card_deinit(void);

#endif