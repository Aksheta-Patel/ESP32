#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/stat.h>

#include "sd_card.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "driver/spi_common.h"
#include "driver/sdspi_host.h"
#include "sdmmc_cmd.h"

#define MOUNT_POINT "/sdcard"

#define FILE_PATH        MOUNT_POINT "/append_result.txt"
#define DELETE_FILE_PATH MOUNT_POINT "/delete_test.txt"
#define RENAME_FILE_PATH MOUNT_POINT "/data.txt"

#define PIN_NUM_MISO 13
#define PIN_NUM_MOSI 11
#define PIN_NUM_CLK  12
#define PIN_NUM_CS   10

static const char *TAG = "SD_CARD";

static sdmmc_card_t *card;


// Check whether a file exists
static bool file_exists(const char *path)
{
    struct stat st;

    ESP_LOGI(TAG, "Checking file: %s", path);

    if (stat(path, &st) == 0)
    {
        ESP_LOGI(TAG, "File exists: %s", path);
        return true;
    }
    else
    {
        ESP_LOGI(TAG, "File does not exist: %s", path);
        return false;
    }
}


// Create a file and write data
static esp_err_t create_and_write_file(const char *path, const char *data)
{
    ESP_LOGI(TAG, "Creating file: %s", path);

    FILE *file = fopen(path, "w");

    if (file == NULL)
    {
        ESP_LOGE(TAG, "File creation failed");
        return ESP_FAIL;
    }

    fprintf(file, "%s", data);

    fclose(file);

    ESP_LOGI(TAG, "File created and data written");

    return ESP_OK;
}


// Read data from a file
static esp_err_t read_file(const char *path)
{
    ESP_LOGI(TAG, "Reading file: %s", path);

    FILE *file = fopen(path, "r");

    if (file == NULL)
    {
        ESP_LOGE(TAG, "File reading failed");
        return ESP_FAIL;
    }

    char buffer[128];

    while (fgets(buffer, sizeof(buffer), file) != NULL)
    {
        printf("%s", buffer);
    }

    fclose(file);

    return ESP_OK;
}


// Append data without deleting previous content
static esp_err_t append_to_file(const char *path, const char *data)
{
    ESP_LOGI(TAG, "Appending data to: %s", path);

    FILE *file = fopen(path, "a");

    if (file == NULL)
    {
        ESP_LOGE(TAG, "Append failed");
        return ESP_FAIL;
    }

    fprintf(file, "%s", data);

    fclose(file);

    ESP_LOGI(TAG, "Data appended successfully");

    return ESP_OK;
}


// Rename a file
static esp_err_t rename_file(const char *old_path, const char *new_path)
{
    ESP_LOGI(TAG, "Renaming %s to %s", old_path, new_path);

    if (rename(old_path, new_path) != 0)
    {
        ESP_LOGE(TAG, "Rename failed");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "File renamed successfully");

    return ESP_OK;
}


// Delete a file
static esp_err_t delete_file(const char *path)
{
    ESP_LOGI(TAG, "Deleting file: %s", path);

    if (remove(path) != 0)
    {
        ESP_LOGE(TAG, "File deletion failed");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "File deleted successfully");

    return ESP_OK;
}


// Display total and free SD card space
static void display_available_space(void)
{
    uint64_t total_bytes;
    uint64_t free_bytes;

    esp_err_t ret = esp_vfs_fat_info(
        MOUNT_POINT,
        &total_bytes,
        &free_bytes
    );

    if (ret == ESP_OK)
    {
        printf("\nSD CARD STORAGE INFORMATION\n");

        printf("Total space: %llu bytes\n",
               (unsigned long long)total_bytes);

        printf("Free space: %llu bytes\n",
               (unsigned long long)free_bytes);

        printf("Used space: %llu bytes\n",
               (unsigned long long)(total_bytes - free_bytes));
    }
    else
    {
        ESP_LOGE(TAG, "Failed to get storage information");
    }
}


// Perform all SD card file operations
void sd_card_file_operations(void)
{
    esp_err_t ret;

    // Remove old test files from previous runs
    if (file_exists(FILE_PATH))
    {
        ret = delete_file(FILE_PATH);

        if (ret != ESP_OK)
            return;
    }

    if (file_exists(DELETE_FILE_PATH))
    {
        ret = delete_file(DELETE_FILE_PATH);

        if (ret != ESP_OK)
            return;
    }

    if (file_exists(RENAME_FILE_PATH))
    {
        ret = delete_file(RENAME_FILE_PATH);

        if (ret != ESP_OK)
            return;
    }


    // 1. Create first file and write data
    ret = create_and_write_file(
        FILE_PATH,
        "Hello ESP32-S3\n"
    );

    if (ret != ESP_OK)
        return;


    // 2. Read first file
    printf("\nFirst file contents:\n");

    ret = read_file(FILE_PATH);

    if (ret != ESP_OK)
        return;


    // 3. Append new data
    ret = append_to_file(
        FILE_PATH,
        "SPI SD card testing\n"
    );

    if (ret != ESP_OK)
        return;


    // 4. Read again to verify appended data
    printf("\nAfter append:\n");

    ret = read_file(FILE_PATH);

    if (ret != ESP_OK)
        return;


    // 5. Create second file
    ret = create_and_write_file(
        DELETE_FILE_PATH,
        "This file will be renamed and deleted\n"
    );

    if (ret != ESP_OK)
        return;


    // 6. Rename second file to data.txt
    ret = rename_file(
        DELETE_FILE_PATH,
        RENAME_FILE_PATH
    );

    if (ret != ESP_OK)
        return;


    // 7. Check whether old filename exists
    printf("\nChecking old filename:\n");

    if (file_exists(DELETE_FILE_PATH))
    {
        printf("delete_test.txt exists\n");
    }
    else
    {
        printf("delete_test.txt does not exist\n");
    }


    // 8. Delete renamed file
    ret = delete_file(RENAME_FILE_PATH);

    if (ret != ESP_OK)
        return;


    // 9. Display storage information
    display_available_space();

    printf("\nAll file operations completed\n");
}


// Mount SD card
esp_err_t sd_card_mount(void)
{
    esp_err_t ret;

    spi_bus_config_t bus_cfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MISO,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000
    };

    ret = spi_bus_initialize(
        SPI2_HOST,
        &bus_cfg,
        SDSPI_DEFAULT_DMA
    );

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SPI bus initialization failed");
        return ret;
    }

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();

    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();

    slot_config.gpio_cs = PIN_NUM_CS;
    slot_config.host_id = SPI2_HOST;

    esp_vfs_fat_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };

    ret = esp_vfs_fat_sdspi_mount(
        MOUNT_POINT,
        &host,
        &slot_config,
        &mount_config,
        &card
    );

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SD card mount failed");

        spi_bus_free(SPI2_HOST);

        return ret;
    }

    ESP_LOGI(TAG, "SD card mounted successfully");

    return ESP_OK;
}


// Unmount SD card
void sd_card_unmount(void)
{
    esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);

    spi_bus_free(SPI2_HOST);

    ESP_LOGI(TAG, "SD card unmounted");
}