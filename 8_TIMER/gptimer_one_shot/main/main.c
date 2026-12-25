#include "esp_err.h"
#include "one_shot_timer.h"

void app_main(void)
{
    // Create configuration structure
    one_shot_config_t config = {
        .led_pin = LED_PIN,
        .resolution_hz = TIMER_RESOLUTION,
        .interval_ticks = TIMER_INTERVAL
    };

    // Initialize one-shot timer
    ESP_ERROR_CHECK(one_shot_timer_init(&config));

    // Wait for timer event
    one_shot_timer_run();
}