#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t spi_init(void);

esp_err_t spi_write(uint8_t *tx_data, int length);

esp_err_t spi_read(uint8_t *rx_data, int length);

#endif