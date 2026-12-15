#ifndef SPI_H
#define SPI_H

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

esp_err_t spi_master_init(void);

esp_err_t spi_send_receive(uint8_t *send_data,
                           uint8_t *recv_data,
                           size_t length);

void spi_master_deinit(void);

#endif