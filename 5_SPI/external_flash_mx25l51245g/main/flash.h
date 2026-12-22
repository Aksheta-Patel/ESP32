#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>
#include "esp_err.h"

/* Flash Initialization */
esp_err_t flash_init(void);

/* Read Flash ID */
void flash_read_id(void);

/* Read Data */
esp_err_t flash_read_data(uint32_t address, uint8_t *data, int length);

/* Erase 4 KB Sector */
esp_err_t flash_erase_sector(uint32_t address);

/* Write Data */
esp_err_t flash_write_data(uint32_t address, uint8_t *data, int length);

#endif