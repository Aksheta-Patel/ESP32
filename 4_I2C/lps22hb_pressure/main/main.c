#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "driver/i2c.h"

#include "esp_log.h"
#include "esp_err.h"

#include "lps22hb.h"

#define SDA_PIN GPIO_NUM_4
#define SCL_PIN GPIO_NUM_5
#define LED_PIN GPIO_NUM_6

#define TEMPERATURE_LIMIT 30.0

static const char *TAG = "LPS22HB";

void app_main(void)
{
    float pressure;
    float temperature;

    // Configure LED
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_PIN, 0);

    // Configure I2C
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000
    };

    // Set I2C configuration
    ESP_ERROR_CHECK(i2c_param_config(I2C_NUM_0, &conf));

    // Install I2C driver
    ESP_ERROR_CHECK(
        i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0)
    );

    ESP_LOGI(TAG, "I2C initialized");

    // Initialize sensor
    ESP_ERROR_CHECK(lps22hb_init());

    // Check sensor ID
    ESP_ERROR_CHECK(lps22hb_who_am_i());

    ESP_LOGI(TAG, "LPS22HB detected successfully");

    // Read sensor values continuously
    while (1)
    {
        // Read pressure
        esp_err_t ret = lps22hb_read_pressure(&pressure);

        if (ret == ESP_OK)
        {
            printf("Pressure: %.2f hPa\n", pressure);
        }
        else
        {
            ESP_LOGE(TAG, "Pressure read failed");
        }

        // Read temperature
        ret = lps22hb_read_temperature(&temperature);

        if (ret == ESP_OK)
        {
            printf("Temperature: %.2f C\n", temperature);

            // Control LED according to temperature
            if (temperature > TEMPERATURE_LIMIT)
            {
                gpio_set_level(LED_PIN, 1);
                printf("Temperature HIGH - LED ON\n");
            }
            else
            {
                gpio_set_level(LED_PIN, 0);
                printf("Temperature NORMAL - LED OFF\n");
            }
        }
        else
        {
            gpio_set_level(LED_PIN, 0);
            ESP_LOGE(TAG, "Temperature read failed");
        }

        printf("-----------------------------\n");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}