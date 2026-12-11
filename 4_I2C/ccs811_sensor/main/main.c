#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "ccs811.h"

#define SDA_PIN 8
#define SCL_PIN 9

void app_main(void)
{
    uint16_t eco2, tvoc;

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000
    };

    i2c_param_config(I2C_NUM_0, &conf);
    i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0);

    if (ccs811_who_am_i(CCS811_ADDRESS) != ESP_OK)
    {
        printf("CCS811 not detected\n");
        return;
    }

    if (ccs811_init() != ESP_OK)
    {
        printf("Initialization failed\n");
        return;
    }

    while (1)
    {
        if (ccs811_read_data(&eco2, &tvoc) == ESP_OK)
        {
            printf("eCO2: %u ppm\n", eco2);
            printf("TVOC: %u ppb\n\n", tvoc);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}