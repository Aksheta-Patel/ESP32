#include "esp_err.h"
#include "gptimer_led.h"

void app_main(void)
{
    // Create configuration structure
    led_timer_config_t config = {
        .led_pin = LED_PIN,
        .resolution_hz = TIMER_RESOLUTION,
        .interval_ticks = TIMER_INTERVAL
    };

    // Initialize GPTimer LED
    ESP_ERROR_CHECK(gptimer_led_init(&config));

    // Start LED blinking
    gptimer_led_run();
}