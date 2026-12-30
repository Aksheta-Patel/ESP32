#include <stdio.h>
#include "rgb_led.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    // Define different colours
    const color_t sample_colors[6] = {
        { .r = 255, .g = 0,   .b = 0   },  // Red
        { .r = 0,   .g = 255, .b = 0   },  // Green
        { .r = 0,   .g = 0,   .b = 255 },  // Blue
        { .r = 255, .g = 255, .b = 0   },  // Yellow
        { .r = 128, .g = 0,   .b = 128 },  // Purple
        { .r = 192, .g = 192, .b = 192 }   // Silver
    };

    // Store colour names
    const char *color_names[6] = {
        "Red", "Green", "Blue",
        "Yellow", "Purple", "Silver"
    };

    // Initialize onboard RGB LED
    ESP_ERROR_CHECK(rgb_led_init());

    printf("Onboard RGB LED initialized\n");

    while (1)
    {
        // Select each colour
        for (int i = 0; i < 6; i++)
        {
            printf("Increasing brightness: %s\n", color_names[i]);

            // Gradually increase brightness
            for (int brightness = 0; brightness <= 255; brightness += 5)
            {
                color_t current_color;

                // Adjust RGB values according to brightness
                current_color.r = (sample_colors[i].r * brightness) / 255;
                current_color.g = (sample_colors[i].g * brightness) / 255;
                current_color.b = (sample_colors[i].b * brightness) / 255;

                // Set LED colour
                ESP_ERROR_CHECK(rgb_led_set_color(&current_color));

                // Small delay for gradual brightness
                vTaskDelay(pdMS_TO_TICKS(50));
            }
        }
    }
}