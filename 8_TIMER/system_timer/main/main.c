#include"system_timer.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    // Prepare timer configuration
    timer_config_t config = {
        .interval = TIMER_INTERVAL,
        .run_time = TIMER_RUN_TIME
    };

    // Start periodic timer
    ESP_ERROR_CHECK(periodic_timer_start(&config));

    // Wait for 5 seconds
    vTaskDelay(pdMS_TO_TICKS(config.run_time));

    // Stop and delete timer
    periodic_timer_stop();
}