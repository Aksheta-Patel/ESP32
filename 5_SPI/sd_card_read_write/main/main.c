#include <stdio.h>

#include "sd_card.h"
#include "esp_log.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "Initializing SD card");

    // Mount SD card
    esp_err_t ret = sd_card_mount();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SD card mount failed");
        return;
    }

    ESP_LOGI(TAG, "SD card mounted successfully");

    // Perform all file operations
    sd_card_file_operations();

    // Unmount SD card
    sd_card_unmount();
}