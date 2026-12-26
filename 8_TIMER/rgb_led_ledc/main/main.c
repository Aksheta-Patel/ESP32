#include <stdio.h>
#include "rgb_led.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    // Define different colours
    const color_t red = { .r = 255, .g = 0, .b = 0 };

    const color_t green = { .r = 0, .g = 255, .b = 0 };

    const color_t blue = { .r = 0, .g = 0, .b = 255 };

    const color_t yellow = { .r = 255, .g = 255, .b = 0 };

    const color_t purple = { .r = 128, .g = 0, .b = 128 };

    const color_t silver = { .r = 192, .g = 192, .b = 192 };

    // Store colours in an array
    const color_t sample_colors[6] = {
        red, green, blue, yellow, purple, silver
    };

    // Store colour names
    const char *color_names[6] = {
        "Red", "Green", "Blue",
        "Yellow", "Purple", "Silver"
    };

    // Initialize onboard RGB LED
    ESP_ERROR_CHECK(rgb_led_init());

    printf("Onboard RGB LED initialized\n");

    // Continuously display different colours
    while (1)
    {
        for (int i = 0; i < 6; i++)
        {
            printf("Displaying: %s\n", color_names[i]);

            // Pass address of current colour structure
            ESP_ERROR_CHECK(rgb_led_set_color(&sample_colors[i]));

            // Wait for 2 seconds
            vTaskDelay(pdMS_TO_TICKS(COLOR_DELAY_MS));
        }
    }
}