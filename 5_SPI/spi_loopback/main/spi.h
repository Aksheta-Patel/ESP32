#ifndef SPI_H
#define SPI_H

#include "esp_err.h"
#include <stdint.h>

esp_err_t spi_init(void);
esp_err_t spi_write(uint8_t *data, int length);
esp_err_t spi_read(uint8_t *data, int length);

#endif