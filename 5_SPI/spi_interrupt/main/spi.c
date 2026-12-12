#include <stdio.h>

#include "spi.h"
#include "driver/spi_master.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PIN_MOSI    11
#define PIN_MISO    13
#define PIN_CLK     12
#define PIN_CS      10

#define SPI_HOST    SPI2_HOST

static spi_device_handle_t spi_device;

static spi_transaction_t transaction;

static uint8_t received_data[128];

esp_err_t spi_init(void)
{
    spi_bus_config_t bus_config = {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .sclk_io_num = PIN_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 128
    };

    spi_device_interface_config_t device_config = {
        .clock_speed_hz = 1000000,
        .mode = 0,
        .spics_io_num = PIN_CS,
        .queue_size = 1
    };

    ESP_ERROR_CHECK(spi_bus_initialize(
        SPI_HOST, &bus_config, SPI_DMA_DISABLED
    ));

    ESP_ERROR_CHECK(spi_bus_add_device(
        SPI_HOST, &device_config, &spi_device
    ));

    printf("SPI Interrupt Initialized\n");

    return ESP_OK;
}


// WRITE operation
esp_err_t spi_write(uint8_t *tx_data, int length)
{
    transaction = (spi_transaction_t){0};

    transaction.length = length * 8;
    transaction.tx_buffer = tx_data;
    transaction.rx_buffer = received_data;

    ESP_ERROR_CHECK(spi_device_queue_trans(
        spi_device, &transaction, portMAX_DELAY
    ));

    spi_transaction_t *result;

    return spi_device_get_trans_result(
        spi_device, &result, portMAX_DELAY
    );
}


// READ operation
esp_err_t spi_read(uint8_t *rx_data, int length)
{
    for (int i = 0; i < length; i++)
    {
        rx_data[i] = received_data[i];
    }

    return ESP_OK;
}