#include <stdio.h>                  // Standard input/output
#include <string.h>                 // Provides memset()

#include "spi.h"                    // SPI function declarations
#include "driver/spi_master.h"      // ESP-IDF SPI master driver
#include "esp_log.h"                // To print log messages

#define SPI_MOSI_PIN 11             // GPIO used to send SPI data
#define SPI_MISO_PIN 13             // GPIO used to receive SPI data
#define SPI_SCLK_PIN 12             // GPIO used for SPI clock
#define SPI_CS_PIN   10             // GPIO used to select SPI device

static const char *TAG = "SPI_DMA"; // Name used in log messages

static spi_device_handle_t spi;     // Handle to access the SPI device


// Initialize SPI with DMA
esp_err_t spi_master_init(void)
{
    spi_bus_config_t buscfg = {     // Configure SPI bus pins
        .mosi_io_num = SPI_MOSI_PIN, // Set MOSI pin
        .miso_io_num = SPI_MISO_PIN, // Set MISO pin
        .sclk_io_num = SPI_SCLK_PIN, // Set clock pin
        .quadwp_io_num = -1,         // Disable write-protect pin
        .quadhd_io_num = -1,         // Disable hold pin
        .max_transfer_sz = 4096      // Maximum transfer size in bytes
    };

    spi_device_interface_config_t devcfg = { // Configure SPI device
        .clock_speed_hz = 1000000,   // SPI clock speed = 1 MHz
        .mode = 0,                   // SPI Mode 0
        .spics_io_num = SPI_CS_PIN,  // Set chip select pin
        .queue_size = 1              // Allow one transaction at a time
    };

    // Initialize SPI bus and automatically select DMA channel
    esp_err_t ret = spi_bus_initialize(
        SPI2_HOST,                   // Use SPI2 peripheral
        &buscfg,                     // Pass SPI bus configuration
        SPI_DMA_CH_AUTO              // Automatically select DMA channel
    );

    if (ret != ESP_OK)               // Check if SPI bus initialization failed
    {
        ESP_LOGE(TAG, "SPI bus initialization failed"); // Print error
        return ret;                  // Return error
    }

    // Attach SPI device to the initialized bus
    ret = spi_bus_add_device(SPI2_HOST, &devcfg, &spi);

    if (ret != ESP_OK)               // Check if device addition failed
    {
        ESP_LOGE(TAG, "SPI device addition failed"); // Print error
        spi_bus_free(SPI2_HOST);     // Release SPI bus
        return ret;                  // Return error
    }

    ESP_LOGI(TAG, "SPI DMA initialized"); // Print success message

    return ESP_OK;                   // Return success
}


// Send and receive data through SPI
esp_err_t spi_send_receive(uint8_t *send_data,
                           uint8_t *recv_data,
                           size_t length)
{
    spi_transaction_t t;             // Create SPI transaction structure

    memset(&t, 0, sizeof(t));        // Set all transaction fields to zero

    t.length = length * 8;           // Set transfer length in bits
    t.tx_buffer = send_data;         // Give SPI the data to transmit
    t.rx_buffer = recv_data;         // Give SPI the buffer for received data

    // Start SPI transmission and reception
    esp_err_t ret = spi_device_transmit(spi, &t);

    if (ret != ESP_OK)               // Check if transfer failed
    {
        ESP_LOGE(TAG, "SPI transfer failed"); // Print error
        return ret;                  // Return error
    }

    return ESP_OK;                   // Transfer successful
}


// Release SPI resources
void spi_master_deinit(void)
{
    spi_bus_remove_device(spi);      // Remove SPI device from bus
    spi_bus_free(SPI2_HOST);         // Release SPI bus and its resources

    ESP_LOGI(TAG, "SPI DMA deinitialized"); // Print completion message
}