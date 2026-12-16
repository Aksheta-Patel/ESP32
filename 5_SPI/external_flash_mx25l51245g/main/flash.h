#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t flash_init(void);      // Initialize SPI communication

void flash_read_id(void);   // Read Flash chip ID

void flash_erase_sector(uint32_t address);     // Erase 4KB sector

void flash_write_data(uint32_t address, uint8_t *data, int length); // Write data into Flash

void flash_read_data(uint32_t address, uint8_t *data, int length);  // Read data from Flash

#endif