#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "bme680.h"

#define SDA_PIN GPIO_NUM_8
#define SCL_PIN GPIO_NUM_9

#define BME680_ADDRESS 0x76

void app_main(void)
{
    i2c_master_bus_handle_t bus_handle;

    // I2C configuration
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7
    };

    // Initialize I2C
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));

    printf("I2C Initialized Successfully!\n");

    // Initialize BME680     
    // Check whether BME680 responds at address 0x76
ESP_ERROR_CHECK(bme680_init(bus_handle, BME680_ADDRESS));

printf("BME680 Initialized Successfully!\n");
  

    float temperature;

    // Read temperature continuously
    while (1)
    {
        esp_err_t result = bme680_read_temperature(&temperature);

        if (result == ESP_OK)
        {
            printf("Temperature: %.2f °C\n", temperature);
        }
        else
        {
            printf("Temperature reading failed!\n");
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}