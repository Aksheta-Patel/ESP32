#include <stdio.h>                  // Standard input/output
#include "spi.h"                    // SPI functions from spi.c
#include "esp_log.h"                // To print messages on the terminal
#include "freertos/FreeRTOS.h"      // FreeRTOS definitions
#include "freertos/task.h"          // Provides vTaskDelay()

static const char *TAG = "MAIN";    // Name used to identify log messages

void app_main(void)                 // Main function where the program starts
{
    esp_err_t ret = spi_master_init();  // Initialize SPI with DMA support

    if (ret != ESP_OK)               // Check whether SPI initialization failed
    {
        ESP_LOGE(TAG, "SPI initialization failed"); // Print error message
        return;                      // Stop the program if initialization fails
    }

    uint8_t send_data[] = {0xAA, 0xBB, 0xCC}; // Data we want to transmit

    uint8_t recv_data[sizeof(send_data)] = {0}; // Empty array to store received data

    while (1)                        // Repeat SPI communication continuously
    {
        ESP_LOGI(TAG, "Sending data over SPI..."); // Print before sending data

        ret = spi_send_receive(      // Send data and receive data together
            send_data,               // Array containing data to send
            recv_data,               // Array where received data is stored
            sizeof(send_data)        // Total number of bytes to transfer (3)
        );

        if (ret != ESP_OK)           // Check whether SPI transfer failed
        {
            ESP_LOGE(TAG, "SPI transfer failed"); // Print error message
        }
        else                         // Execute when SPI transfer succeeds
        {
            ESP_LOGI(TAG, "Received data:"); // Print received data heading

            for (int i = 0; i < sizeof(recv_data); i++) // Read each received byte
            {
                ESP_LOGI(TAG, "Received: 0x%02X", recv_data[i]); // Print byte in hexadecimal
            }
        }

        vTaskDelay(pdMS_TO_TICKS(2000)); // Wait 2 seconds before next transfer
    }
}