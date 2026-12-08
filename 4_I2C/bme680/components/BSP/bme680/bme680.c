#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

#include "bme680.h"
#include "esp_rom_sys.h"
#include "driver/i2c_master.h"

// BME680 Register Addresses
#define CHIP_ID_REG       0xD0
#define RESET_REG         0xE0
#define CTRL_HUM_REG      0x72
#define CTRL_MEAS_REG     0x74
#define TEMP_MSB_REG      0x22

// Expected Chip ID
#define BME680_CHIP_ID    0x61

// Sensor handle
static i2c_master_dev_handle_t sensor;

// Temperature calibration values
static uint16_t par_t1;
static int16_t par_t2;
static int8_t par_t3;

static int sensor_initialized = 0;


// Write data into a register
static esp_err_t write_register(uint8_t reg, uint8_t data)
{
    uint8_t buffer[2] = {reg, data};

    return i2c_master_transmit(sensor, buffer, 2, 1000);
}


// Read data from registers
static esp_err_t read_register(uint8_t reg, uint8_t *data, size_t length)
{
    return i2c_master_transmit_receive(
        sensor,
        &reg,
        1,
        data,
        length,      
        1000
    );
}


// Initialize BME680
esp_err_t bme680_init(i2c_master_bus_handle_t bus, uint8_t address)
{
    esp_err_t ret;

    // Configure I2C device
    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = 100000
    };

    // Add sensor to I2C bus
    ret = i2c_master_bus_add_device(
        bus,
        &device_config,
        &sensor
    );

    if (ret != ESP_OK)
    {
        printf("Failed to add BME680 device: %s\n",
               esp_err_to_name(ret));
        return ret;
    }

    // Reset sensor
    ret = write_register(RESET_REG, 0xB6);

    if (ret != ESP_OK)
    {
        printf("Sensor reset failed: %s\n",
               esp_err_to_name(ret));
        return ret;
    }

    // Wait for reset
    esp_rom_delay_us(10000);

    // Read chip ID
    uint8_t chip_id = 0;

    ret = read_register(CHIP_ID_REG, &chip_id, 1);

    if (ret != ESP_OK)
    {
        printf("Failed to read chip ID: %s\n",
               esp_err_to_name(ret));
        return ret;
    }

    printf("BME680 Chip ID: 0x%02X\n", chip_id);

    if (chip_id != BME680_CHIP_ID)
    {
        printf("Incorrect chip ID! Expected: 0x61\n");
        return ESP_ERR_NOT_FOUND;
    }

    printf("BME680 chip detected successfully!\n");

    // Read temperature calibration data
    uint8_t data[2];

    ret = read_register(0xE9, data, 2);

    if (ret != ESP_OK)
        return ret;

    par_t1 = (uint16_t)(data[1] << 8) | data[0];

    ret = read_register(0x8A, data, 2);

    if (ret != ESP_OK)
        return ret;

    par_t2 = (int16_t)((data[1] << 8) | data[0]);

    ret = read_register(0x8C, data, 1);

    if (ret != ESP_OK)
        return ret;

    par_t3 = (int8_t)data[0];

    // Configure humidity oversampling
    ret = write_register(CTRL_HUM_REG, 0x01);

    if (ret != ESP_OK)
        return ret;

    sensor_initialized = 1;

    printf("BME680 initialization completed!\n");

    return ESP_OK;
}


// Read temperature from BME680
esp_err_t bme680_read_temperature(float *temperature)
{
    if (!sensor_initialized || temperature == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    // Declare return variable
    esp_err_t ret;

    // Configure temperature measurement
    ret = write_register(CTRL_MEAS_REG, 0x41);

    if (ret != ESP_OK)
    {
        return ret;
    }

    // Wait for measurement
    esp_rom_delay_us(10000);

    // Read temperature registers
    uint8_t data[3];

    ret = read_register(TEMP_MSB_REG, data, 3);

    if (ret != ESP_OK)
    {
        return ret;
    }

    // Convert three bytes into 20-bit ADC value
    int32_t adc_temp =
        ((uint32_t)data[0] << 12) |
        ((uint32_t)data[1] << 4) |
        (data[2] >> 4);

    // Calculate compensated temperature
    double var1;
    double var2;
    double t_fine;

    var1 = ((double)adc_temp / 16384.0 -
            (double)par_t1 / 1024.0) * par_t2;

    var2 = (((double)adc_temp / 131072.0 -
             (double)par_t1 / 8192.0) *
            ((double)adc_temp / 131072.0 -
             (double)par_t1 / 8192.0)) *
            ((double)par_t3 * 16.0);

    t_fine = var1 + var2;

    *temperature = (float)(t_fine / 5120.0);

    return ESP_OK;
}