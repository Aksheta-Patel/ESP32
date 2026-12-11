#include "lps22hb.h"
#include <stdio.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <driver/i2c.h>

static const char *TAG = "LPS22HB";// to print sensor name 

// Write one byte to sensor
esp_err_t i2c_write_byte(uint8_t reg, uint8_t data)// to write data
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (LPS22HB_ADDRESS << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_write_byte(cmd, data, true);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_PERIOD_MS);

    i2c_cmd_link_delete(cmd);

    return ret;
}

// Read bytes from sensor
esp_err_t i2c_read_bytes(uint8_t reg, uint8_t *data, size_t len)// to read data 
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (LPS22HB_ADDRESS << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (LPS22HB_ADDRESS << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, data, len, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_PERIOD_MS);

    i2c_cmd_link_delete(cmd);

    return ret;// ret stores result 
}

// Initialize sensor
esp_err_t lps22hb_init(void)
{
    i2c_write_byte(RES_CONF, 0x01);
    return i2c_write_byte(CTRL_REG1, 0x32);
}

// Check sensor ID
esp_err_t lps22hb_who_am_i(void)
{
    uint8_t id;

    esp_err_t ret = i2c_read_bytes(WHO_AM_I_REG, &id, 1);

    if (ret == ESP_OK && id == EXPECTED_WHO_AM_I)
    {
        ESP_LOGI(TAG, "LPS22HB detected");
        return ESP_OK;
    }

    ESP_LOGE(TAG, "LPS22HB not detected");
    return ESP_FAIL;
}

// Read pressure
esp_err_t lps22hb_read_pressure(float *pressure)
{
    uint8_t data[3];

    esp_err_t ret = i2c_read_bytes(PRESS_OUT_XL, data, 3);

    if (ret == ESP_OK)
    {
        int32_t raw = (data[2] << 16) | (data[1] << 8) | data[0];

        *pressure = raw / 4096.0f;
    }

    return ret;
}

// Read temperature
esp_err_t lps22hb_read_temperature(float *temperature)
{
    uint8_t data[2];

    esp_err_t ret = i2c_read_bytes(TEMP_OUT_L, data, 2);

    if (ret == ESP_OK)
    {
        int16_t raw = (data[1] << 8) | data[0];

        *temperature = raw / 100.0f;
    }

    return ret;
}