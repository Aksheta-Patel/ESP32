#include <stdio.h>
#include "sd_card.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "esp_log.h"
#include "driver/spi_master.h"
#include "driver/sdspi_host.h"

#define MOUNT_POINT "/sdcard"   // Location where the SD card will be accessed

// ESP32-S3 SPI pin connections
#define PIN_NUM_MISO  13        // Data received from SD card
#define PIN_NUM_MOSI  11        // Data sent to SD card
#define PIN_NUM_CLK   12        // SPI clock signal
#define PIN_NUM_CS    10        // Selects the SD card

static const char *TAG = "SD_CARD";  // Tag used for printing log messages

static sdmmc_card_t *card;       // Stores information about the SD card

// Function to initialize SPI and mount the SD card
esp_err_t sd_card_mount(void)
{
    esp_err_t ret;               // Stores the result of each operation

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();  // Select SPI mode for SD card communication

    // Configuration for the FAT filesystem
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,  // Do not format the card if mounting fails
        .max_files = 5,                   // Allow a maximum of 5 files to be open
        .allocation_unit_size = 16 * 1024 // Set filesystem allocation unit to 16 KB
    };

    // Configuration of SPI communication pins
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = PIN_NUM_MOSI,  // Set MOSI pin
        .miso_io_num = PIN_NUM_MISO,  // Set MISO pin
        .sclk_io_num = PIN_NUM_CLK,   // Set clock pin
        .quadwp_io_num = -1,          // Quad SPI is not used
        .quadhd_io_num = -1,          // Quad SPI is not used
        .max_transfer_sz = 4000      // Maximum transfer size is 4000 bytes
    };

    ESP_LOGI(TAG, "Initializing SPI");

    // Initialize the SPI bus using the selected pins
    ret = spi_bus_initialize(host.slot, &bus_cfg, SDSPI_DEFAULT_DMA);

    if (ret != ESP_OK)
    {
        return ret;                // Stop if SPI initialization fails
    }

    // Get the default SD card device configuration
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();

    slot_config.gpio_cs = PIN_NUM_CS;  // Set the chip select pin
    slot_config.host_id = host.slot;   // Connect the SD card to this SPI host

    ESP_LOGI(TAG, "Mounting SD card");

    // Mount the SD card and connect its FAT filesystem
    ret = esp_vfs_fat_sdspi_mount(
        MOUNT_POINT,       // Location to access the SD card
        &host,             // SPI host configuration
        &slot_config,      // SD card pin configuration
        &mount_config,     // Filesystem configuration
        &card              // Store SD card information here
    );

    if (ret != ESP_OK)
    {
        spi_bus_free(host.slot);  // Release SPI bus if mounting fails
        return ret;               // Return the error
    }

    ESP_LOGI(TAG, "SD card mounted successfully");

    // Display SD card information in the terminal
    sdmmc_card_print_info(stdout, card);

    return ESP_OK;                // Return success
}

// Function to unmount the SD card
esp_err_t sd_card_unmount(void)
{
    esp_err_t ret;                // Stores the result

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();  // Get the SPI host configuration

    // Unmount the FAT filesystem
    ret = esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);

    if (ret != ESP_OK)
    {
        return ret;               // Stop if unmounting fails
    }

    ESP_LOGI(TAG, "SD card unmounted successfully");

    // Release the SPI bus after unmounting
    spi_bus_free(host.slot);

    return ESP_OK;                // Return success
}