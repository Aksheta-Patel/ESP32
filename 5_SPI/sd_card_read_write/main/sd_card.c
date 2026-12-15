#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "sd_card.h"
#include "esp_log.h"

#include "driver/spi_common.h"
#include "driver/sdspi_host.h"
#include "sdmmc_cmd.h"//provides functions to read and write 

// ESP32 pins connected to SD card
#define PIN_NUM_MISO  13
#define PIN_NUM_MOSI  11
#define PIN_NUM_CLK   12
#define PIN_NUM_CS    10 

// Sector number to read and write
#define SECTOR_NUMBER 100

// One sector contains 512 bytes
#define SECTOR_SIZE   512

static const char *TAG = "SD_CARD";

// Stores information about the SD card
static sdmmc_card_t card;

// Stores the SD card SPI device handle
static sdspi_dev_handle_t sd_handle;

// Temporary buffers to send and receive data
static uint32_t write_buffer[128];
static uint32_t read_buffer[128];

// Initialize SD card
esp_err_t sd_card_init(void)
{
    esp_err_t ret;

    // Configure SPI pins
    spi_bus_config_t bus_config = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MISO,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = SECTOR_SIZE
    };

    // Initialize SPI bus
    ret = spi_bus_initialize(SPI2_HOST, &bus_config, SDSPI_DEFAULT_DMA);

    if (ret != ESP_OK)
        return ret;

    // Initialize SD card SPI driver
    ret = sdspi_host_init();

    if (ret != ESP_OK)
        return ret;

    // Configure SD card CS pin
    sdspi_device_config_t device_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    device_config.gpio_cs = PIN_NUM_CS;
    device_config.host_id = SPI2_HOST;

    // Connect SD card to SPI bus
    ret = sdspi_host_init_device(&device_config, &sd_handle);

    if (ret != ESP_OK)
        return ret;

    // Get default SPI host configuration
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = sd_handle;

    // Initialize SD card and get its information
    ret = sdmmc_card_init(&host, &card);

    if (ret != ESP_OK)
        return ret;

    ESP_LOGI(TAG, "SD card initialized successfully");

    // Print SD card information
    sdmmc_card_print_info(stdout, &card);

    return ESP_OK;
}

// Write data directly to sector 100
esp_err_t sd_card_write(void)
{
    // Clear the write buffer
    memset(write_buffer, 0, SECTOR_SIZE);

    // Store text in the write buffer
    snprintf((char *)write_buffer, SECTOR_SIZE,
             "ESP32 direct sector write test");

    // Write one sector to the SD card
    esp_err_t ret = sdmmc_write_sectors(
        &card,
        write_buffer,
        SECTOR_NUMBER,
        1
    );

    if (ret == ESP_OK)
        ESP_LOGI(TAG, "Data written to sector %d", SECTOR_NUMBER);

    return ret;
}

// Read data directly from sector 100
esp_err_t sd_card_read(void)
{
    // Clear the read buffer
    memset(read_buffer, 0, SECTOR_SIZE);

    // Read one sector from the SD card
    esp_err_t ret = sdmmc_read_sectors(
        &card,
        read_buffer,
        SECTOR_NUMBER,
        1
    );

    if (ret == ESP_OK)
    {
        // Print the sector number and received data
        ESP_LOGI(TAG, "Data read from sector %d", SECTOR_NUMBER);
        ESP_LOGI(TAG, "Received data: %s", (char *)read_buffer);
    }

    return ret;
}

// Release SD card resources
void sd_card_deinit(void)
{
    // Remove SD card from SPI bus
    sdspi_host_remove_device(sd_handle);

    // Deinitialize SD SPI host
    sdspi_host_deinit();

    // Free SPI bus
    spi_bus_free(SPI2_HOST);

    ESP_LOGI(TAG, "SD card resources released");
}