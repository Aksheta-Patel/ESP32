#include <stdio.h>
#include "esp_sleep.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BUTTON GPIO_NUM_0
#define LED GPIO_NUM_2

RTC_DATA_ATTR int count = 0;

void app_main(void)
{
    gpio_set_direction(BUTTON, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BUTTON, GPIO_PULLUP_ONLY);
    gpio_set_direction(LED, GPIO_MODE_OUTPUT);

    count++;

    if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0)
    {
        printf("Woken up by BOOT button!\n");
    }
    else
    {
        printf("ESP32 Started!\n");
    }

    printf("Wakeup count: %d\n", count);

    gpio_set_level(LED, 1);
    printf("LED ON\n");

    vTaskDelay(pdMS_TO_TICKS(3000));

    gpio_set_level(LED, 0);
    printf("LED OFF\n");

    esp_sleep_enable_ext0_wakeup(BUTTON, 0);

    printf("Entering Deep Sleep...\n");
    esp_deep_sleep_start();
}