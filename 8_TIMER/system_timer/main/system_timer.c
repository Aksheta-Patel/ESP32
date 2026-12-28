#include "system_timer.h"

#include "esp_timer.h"
#include "esp_log.h"

static const char *TAG = "PERIODIC_TIMER";

static esp_timer_handle_t timer;

// This function executes every time the timer expires
static void timer_callback(void *arg)
{
    ESP_LOGI(TAG, "Timer run periodically");
}

// Create and start the timer
esp_err_t periodic_timer_start(const timer_config_t *config)
{
    // Timer configuration
    const esp_timer_create_args_t timer_args = {
        .callback = timer_callback,
        .name = "example_timer"
    };

    // Create timer
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &timer));

    // Start timer periodically
    ESP_ERROR_CHECK(
        esp_timer_start_periodic(timer, config->interval)
    );

    ESP_LOGI(TAG, "Timer started");

    return ESP_OK;
}

// Stop and delete the timer
void periodic_timer_stop(void)
{
    ESP_ERROR_CHECK(esp_timer_stop(timer));

    ESP_ERROR_CHECK(esp_timer_delete(timer));

    ESP_LOGI(TAG, "Timer stopped and deleted");
}