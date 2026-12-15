#include <stdio.h>
#include "esp_log.h"
#include "sd_card.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    esp_err_t ret;

    // Initialize SD card
    ret = sd_card_init();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SD card initialization failed");
        return;
    }

    // Write data to sector
    ret = sd_card_write();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Sector write failed");
        sd_card_deinit();
        return;
    }

    // Read data from sector
    ret = sd_card_read();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Sector read failed");
        sd_card_deinit();
        return;
    }

    ESP_LOGI(TAG, "Sector read and write completed");

    // Release SD card
    sd_card_deinit();
}