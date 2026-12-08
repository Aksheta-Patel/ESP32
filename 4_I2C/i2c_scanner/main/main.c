#include <stdio.h>
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_err.h"

#define SDA_PIN GPIO_NUM_8
#define SCL_PIN GPIO_NUM_9

void app_main(void)
{
    i2c_master_bus_handle_t bus_handle;

    // I2C configuration
    i2c_master_bus_config_t i2c_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };

    // Initialize I2C master
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_config, &bus_handle));

    printf("\nI2C Scanner Started!\n");

    // Scan valid 7-bit I2C addresses
    for (int address = 0x08; address <= 0x77; address++)
    {
        // Check whether a device responds
        esp_err_t result = i2c_master_probe(bus_handle, address, 100);

        // If device responds with ACK
        if (result == ESP_OK)
        {
            printf("Device found at address: 0x%02X\n", address);
        }
    }

    printf("\nI2C Scanning Completed!\n");
}