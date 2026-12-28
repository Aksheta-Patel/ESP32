#include <stdio.h>
#include "esp_sleep.h"
#include "esp_log.h"

#define SLEEP_DURATION_US (5 * 1000000)

void app_main(void)
{
    ESP_LOGI("SLEEP", "ESP32 Started");

    ESP_LOGI("SLEEP", "Entering Deep Sleep for 5 seconds...");

    esp_sleep_enable_timer_wakeup(SLEEP_DURATION_US);

    esp_deep_sleep_start();
}