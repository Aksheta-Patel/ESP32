#ifndef BME680_H
#define BME680_H

#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

esp_err_t bme680_init(i2c_master_bus_handle_t bus, uint8_t address);

esp_err_t bme680_read_temperature(float *temperature);

#endif 