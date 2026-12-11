#ifndef CCS811_H
#define CCS811_H

#include <stdint.h>
#include "esp_err.h"

/* CCS811 I2C Address */

#define CCS811_ADDRESS          0x5A

/* CCS811 Registers */

#define STATUS_REG              0x00
#define MEAS_MODE_REG           0x01
#define ALG_RESULT_DATA         0x02
#define HW_ID_REG               0x20
#define ERROR_ID_REG            0xE0
#define APP_START               0xF4

#define EXPECTED_HW_ID          0x81

/* Function declarations */

esp_err_t i2c_write_byte(uint8_t device_addr, uint8_t reg_addr, uint8_t data);

esp_err_t i2c_read_bytes(uint8_t device_addr, uint8_t reg_addr, uint8_t *data, size_t len);

esp_err_t ccs811_init(void);

esp_err_t ccs811_who_am_i(uint8_t device_addr);

esp_err_t ccs811_read_data(uint16_t *eco2, uint16_t *tvoc);

#endif