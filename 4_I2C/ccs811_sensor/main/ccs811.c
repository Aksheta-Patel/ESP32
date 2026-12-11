#include "ccs811.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"

esp_err_t i2c_write_byte(uint8_t addr, uint8_t reg, uint8_t data)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_write_byte(cmd, data, true);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 100 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    return ret;
}

esp_err_t i2c_read_bytes(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, data, len, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 100 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    return ret;
}

esp_err_t ccs811_init(void)
{
    uint8_t status;

    esp_err_t ret = i2c_read_bytes(CCS811_ADDRESS, STATUS_REG, &status, 1);

    if (ret != ESP_OK || !(status & 0x10))
        return ESP_FAIL;

    if (!(status & 0x80))
    {
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();

        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (CCS811_ADDRESS << 1) | I2C_MASTER_WRITE, true);
        i2c_master_write_byte(cmd, APP_START, true);
        i2c_master_stop(cmd);

        ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 100 / portTICK_PERIOD_MS);
        i2c_cmd_link_delete(cmd);

        if (ret != ESP_OK)
            return ret;

        vTaskDelay(pdMS_TO_TICKS(100));
    }

    return i2c_write_byte(CCS811_ADDRESS, MEAS_MODE_REG, 0x10);
}

esp_err_t ccs811_who_am_i(uint8_t addr)
{
    uint8_t id;

    esp_err_t ret = i2c_read_bytes(addr, HW_ID_REG, &id, 1);

    if (ret != ESP_OK)
        return ret;

    return (id == EXPECTED_HW_ID) ? ESP_OK : ESP_FAIL;
}

esp_err_t ccs811_read_data(uint16_t *eco2, uint16_t *tvoc)
{
    uint8_t status;
    uint8_t data[4];

    esp_err_t ret = i2c_read_bytes(CCS811_ADDRESS, STATUS_REG, &status, 1);

    if (ret != ESP_OK)
        return ret;

    if (status & 0x01)
        return ESP_FAIL;

    if (!(status & 0x08))
        return ESP_ERR_NOT_FOUND;

    ret = i2c_read_bytes(CCS811_ADDRESS, ALG_RESULT_DATA, data, 4);

    if (ret == ESP_OK)
    {
        *eco2 = (data[0] << 8) | data[1];
        *tvoc = (data[2] << 8) | data[3];
    }

    return ret;
}