#include <stdio.h>
#include "sd_card.h"
#include "esp_log.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "Starting SD card mounting");

    ret = sd_card_mount();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SD card mount failed");
        return;
    }

    ESP_LOGI(TAG, "SD card is ready");

    // Perform SD card write operation here.

    // Perform SD card read operation here.

    // Close all opened files before unmounting.

    ESP_LOGI(TAG, "File operations completed");

    ret = sd_card_unmount();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SD card unmount failed");
        return;
    }

    ESP_LOGI(TAG, "SD card operation completed");
}