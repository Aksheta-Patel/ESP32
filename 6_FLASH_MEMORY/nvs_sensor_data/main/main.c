#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "nvs_flash.h"
#include "nvs.h"
#include "esp_err.h"

// Structure containing sensor readings
typedef struct
{
    float temperature;
    float humidity;
    float pressure;
    uint16_t eco2;
    uint16_t tvoc;
} sensor_data_t;

void app_main(void)
{
    esp_err_t ret;

    // Variable to store sensor data
    sensor_data_t write_data = {
        .temperature = 28.5,
        .humidity = 60.2,
        .pressure = 1013.2,
        .eco2 = 400,
        .tvoc = 0
    };

    // Variable to receive data from NVS
    sensor_data_t read_data;

    // NVS handle used to access stored data
    nvs_handle_t my_handle;

    printf("\nESP32 NVS START\n");

    // Step 1: Initialize NVS Flash
    ret = nvs_flash_init();

    // Check whether NVS needs to be erased and initialized again
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        printf("NVS Erase Required!\n");

        ESP_ERROR_CHECK(nvs_flash_erase());

        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    printf("NVS Initialized Successfully!\n");

    // Step 2: Open a namespace
    ret = nvs_open("sensor_data", NVS_READWRITE, &my_handle);

    if (ret != ESP_OK)
    {
        printf("NVS Open Failed!\n");
        return;
    }

    printf("Namespace Opened Successfully!\n");

    // Step 3: Write complete structure into NVS
    ret = nvs_set_blob(my_handle, "reading", &write_data,
                       sizeof(write_data));

    if (ret != ESP_OK)
    {
        printf("NVS Write Failed!\n");
        nvs_close(my_handle);
        return;
    }

    printf("Sensor Structure Written Successfully!\n");

    // Step 4: Commit changes to NVS
    ret = nvs_commit(my_handle);

    if (ret != ESP_OK)
    {
        printf("NVS Commit Failed!\n");
        nvs_close(my_handle);
        return;
    }

    printf("NVS Commit Successful!\n");

    // Step 5: Read structure from NVS
    size_t required_size = sizeof(read_data);

    ret = nvs_get_blob(my_handle, "reading", &read_data,
                       &required_size);

    if (ret != ESP_OK)
    {
        printf("NVS Read Failed!\n");
        nvs_close(my_handle);
        return;
    }

    printf("Sensor Structure Read Successfully!\n");

    // Step 6: Display received sensor values
    printf("\n--- SENSOR DATA FROM NVS ---\n");

    printf("Temperature : %.2f C\n", read_data.temperature);
    printf("Humidity    : %.2f %%\n", read_data.humidity);
    printf("Pressure    : %.2f hPa\n", read_data.pressure);
    printf("eCO2        : %u ppm\n", (unsigned int)read_data.eco2);
    printf("TVOC        : %u ppb\n", (unsigned int)read_data.tvoc);

    // Step 7: Close NVS namespace
    nvs_close(my_handle);

    printf("\nNVS Training Completed!\n");
}