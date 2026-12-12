#include <stdio.h>

#include "sd_card.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "esp_log.h"
#include "driver/spi_master.h"
#include "driver/sdspi_host.h"

#define MOUNT_POINT "/sdcard"

#define PIN_NUM_MISO  13
#define PIN_NUM_MOSI  11
#define PIN_NUM_CLK   12
#define PIN_NUM_CS    10

static const char *TAG = "SD_CARD";

static sdmmc_card_t *card;
static sdmmc_host_t host = SDSPI_HOST_DEFAULT();

esp_err_t sd_card_mount(void)
{
    esp_err_t ret;

    // SD card mounting configuration
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };

    ESP_LOGI(TAG, "Initializing SD card");

    // Configure SPI pins
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MISO,
        .sclk_io_num = PIN_NUM_CLK,
        .max_transfer_sz = 4000
    };

    // Initialize SPI bus
    ret = spi_bus_initialize(host.slot, &bus_cfg, SDSPI_DEFAULT_DMA);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI initialization failed");
        return ret;
    }

    ESP_LOGI(TAG, "SPI bus initialized");

    // Configure SD card CS pin
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();

    slot_config.gpio_cs = PIN_NUM_CS;
    slot_config.host_id = host.slot;

    ESP_LOGI(TAG, "Mounting SD card");

    // Mount SD card filesystem
    ret = esp_vfs_fat_sdspi_mount(
        MOUNT_POINT,
        &host,
        &slot_config,
        &mount_config,
        &card
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SD card mounting failed");

        spi_bus_free(host.slot);

        return ret;
    }

    ESP_LOGI(TAG, "SD card mounted successfully");

    // Print SD card information
    sdmmc_card_print_info(stdout, card);

    return ESP_OK;
}

esp_err_t sd_card_unmount(void)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "Unmounting SD card");

    ret = esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SD card unmount failed");
        return ret;
    }

    // Free SPI bus
    spi_bus_free(host.slot);

    ESP_LOGI(TAG, "SD card unmounted successfully");

    return ESP_OK;
}