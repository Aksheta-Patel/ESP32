#include "esp_err.h"
#include "sensor_sampling.h"

void app_main(void)
{
    sensor_config_t config = {
        .resolution_hz = TIMER_RESOLUTION,
        .interval_ticks = TIMER_INTERVAL
    };

    ESP_ERROR_CHECK(sensor_sampling_init(&config));

    sensor_sampling_run();
}