#include <stdio.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "spi.h"
#include "esp_err.h"

void app_main(void)
{
    uint8_t tx_data[] = "HELLO SPI";
    uint8_t rx_data[sizeof(tx_data)] = {0};

    ESP_ERROR_CHECK(spi_init());

    while (1)
    {
        // WRITE operation
        ESP_ERROR_CHECK(spi_write(tx_data, sizeof(tx_data)));

        // READ operation
        ESP_ERROR_CHECK(spi_read(rx_data, sizeof(rx_data)));

        printf("Transmitted: %s\n", tx_data);
        printf("Received:    %s\n\n", rx_data);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}