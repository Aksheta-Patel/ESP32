#include "rgb_led.h"
#include "led_strip.h"
#include "led_strip_rmt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// LED strip handle
static led_strip_handle_t led_strip;

// Initialize onboard RGB LED
esp_err_t rgb_led_init(void)
{
    // Common LED strip configuration
    led_strip_config_t strip_config = {
        .strip_gpio_num = RGB_LED_GPIO,
        .max_leds = RGB_LED_COUNT,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
        .flags.invert_out = false
    };

    // RMT configuration
    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = RMT_RESOLUTION_HZ,
        .mem_block_symbols = 64,
        .flags.with_dma = false
    };

    // Create LED strip device using RMT
    return led_strip_new_rmt_device(
        &strip_config,
        &rmt_config,
        &led_strip
    );
}

// Set RGB LED colour
esp_err_t rgb_led_set_color(const color_t *color)
{
    // Store RGB values for the onboard LED
    ESP_ERROR_CHECK(led_strip_set_pixel(
        led_strip,
        0,
        color->r,
        color->g,
        color->b
    ));

    // Send colour data to the physical LED
    return led_strip_refresh(led_strip);
}

// Gradually increase LED brightness
esp_err_t rgb_led_increase_brightness(const color_t *color)
{
    color_t current_color;

    // Increase brightness from 0 to 255
    for (int brightness = 0; brightness <= 255; brightness += 5)
    {
        // Calculate RGB values according to brightness
        current_color.r = (color->r * brightness) / 255;
        current_color.g = (color->g * brightness) / 255;
        current_color.b = (color->b * brightness) / 255;

        // Update LED colour
        esp_err_t ret = rgb_led_set_color(&current_color);

        if (ret != ESP_OK)
        {
            return ret;
        }

        // Wait 50 milliseconds
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    return ESP_OK;
}

// Turn OFF onboard RGB LED
esp_err_t rgb_led_off(void)
{
    return led_strip_clear(led_strip);
}