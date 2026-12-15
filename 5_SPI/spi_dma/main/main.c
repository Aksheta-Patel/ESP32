#include <stdio.h>

#include "spi.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    // Initialize SPI with DMA
    esp_err_t ret = spi_master_init();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SPI initialization failed");
        return;
    }

    // Data to be sent
    uint8_t send_data[] = {0xAA, 0xBB, 0xCC};

    uint8_t recv_data[sizeof(send_data)] = {0};

    while (1)
    {
        ESP_LOGI(TAG, "Sending data over SPI...");

        ret = spi_send_receive(
            send_data,
            recv_data,
            sizeof(send_data)
        );

        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG, "SPI transfer failed");
        }
        else
        {
            ESP_LOGI(TAG, "Received data:");

            for (int i = 0; i < sizeof(recv_data); i++)
            {
                ESP_LOGI(TAG, "Received: 0x%02X", recv_data[i]);
            }
        }

        // Wait for 2 seconds
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}