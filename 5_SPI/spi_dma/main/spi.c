#include <stdio.h>
#include <string.h>

#include "spi.h"
#include "driver/spi_master.h"
#include "esp_log.h"

#define SPI_MOSI_PIN 11
#define SPI_MISO_PIN 13
#define SPI_SCLK_PIN 12
#define SPI_CS_PIN   10

static const char *TAG = "SPI_DMA";

// SPI device handle
static spi_device_handle_t spi;


// Function to initialize SPI with DMA
esp_err_t spi_master_init(void)
{
    spi_bus_config_t buscfg = {
        .mosi_io_num = SPI_MOSI_PIN,
        .miso_io_num = SPI_MISO_PIN,
        .sclk_io_num = SPI_SCLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1000000,
        .mode = 0,
        .spics_io_num = SPI_CS_PIN,
        .queue_size = 1
    };

    // Initialize SPI bus with automatic DMA channel selection
    esp_err_t ret = spi_bus_initialize(
        SPI2_HOST,
        &buscfg,
        SPI_DMA_CH_AUTO
    );

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SPI bus initialization failed");
        return ret;
    }

    // Attach SPI device to bus
    ret = spi_bus_add_device(SPI2_HOST, &devcfg, &spi);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SPI device addition failed");
        spi_bus_free(SPI2_HOST);
        return ret;
    }

    ESP_LOGI(TAG, "SPI DMA initialized");

    return ESP_OK;
}


// Function to send and receive data using DMA
esp_err_t spi_send_receive(uint8_t *send_data,
                           uint8_t *recv_data,
                           size_t length)
{
    spi_transaction_t t;

    memset(&t, 0, sizeof(t));

    t.length = length * 8;
    t.tx_buffer = send_data;
    t.rx_buffer = recv_data;

    // Transmit and receive data using DMA
    esp_err_t ret = spi_device_transmit(spi, &t);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SPI transfer failed");
        return ret;
    }

    return ESP_OK;
}


// Function to release SPI resources
void spi_master_deinit(void)
{
    spi_bus_remove_device(spi);
    spi_bus_free(SPI2_HOST);

    ESP_LOGI(TAG, "SPI DMA deinitialized");
}