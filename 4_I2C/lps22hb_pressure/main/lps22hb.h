#ifndef LPS22HB_H
#define LPS22HB_H

#include <stdint.h>
#include "esp_err.h"

#define LPS22HB_ADDRESS       0x5C

#define WHO_AM_I_REG          0x0F
#define EXPECTED_WHO_AM_I     0xB1

#define CTRL_REG1             0x10// controls sensor operations
#define RES_CONF              0x1A// controls pressure and temp 

#define PRESS_OUT_XL          0x28// to store pressure
#define TEMP_OUT_L            0x2B// to store temp 

esp_err_t i2c_write_byte(uint8_t device_addr,
                         uint8_t reg_addr,
                         uint8_t data);

esp_err_t i2c_read_bytes(uint8_t device_addr,
                         uint8_t reg_addr,
                         uint8_t *data,
                         size_t len);// num of bytes to read

esp_err_t lps22hb_init(void);

esp_err_t lps22hb_who_am_i(void);

esp_err_t lps22hb_read_pressure(float *pressure_hPa);

esp_err_t lps22hb_read_temperature(float *temperature_C);

#endif