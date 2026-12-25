#include <stdio.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "driver/gptimer.h"
#include "driver/temperature_sensor.h"

#include "esp_log.h"
#include "sensor_sampling.h"

static const char *TAG = "TEMP_SENSOR";

static QueueHandle_t timer_queue;
static gptimer_handle_t timer;
static temperature_sensor_handle_t temp_handle;

static bool timer_callback(gptimer_handle_t timer,
                           const gptimer_alarm_event_data_t *edata,
                           void *user_ctx)
{
    uint32_t event = 1;

    BaseType_t high_task_woken = pdFALSE;

    xQueueSendFromISR(timer_queue, &event, &high_task_woken);

    return high_task_woken == pdTRUE;
}

esp_err_t sensor_sampling_init(const sensor_config_t *config)
{
    timer_queue = xQueueCreate(QUEUE_LENGTH, sizeof(uint32_t));

    if (timer_queue == NULL)
    {
        return ESP_ERR_NO_MEM;
    }

    temperature_sensor_config_t temp_config =
        TEMPERATURE_SENSOR_CONFIG_DEFAULT(20, 50);

    ESP_ERROR_CHECK(temperature_sensor_install(&temp_config, &temp_handle));

    ESP_ERROR_CHECK(temperature_sensor_enable(temp_handle));

    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = config->resolution_hz
    };

    ESP_ERROR_CHECK(gptimer_new_timer(&timer_config, &timer));

    gptimer_event_callbacks_t callbacks = {
        .on_alarm = timer_callback
    };

    ESP_ERROR_CHECK(gptimer_register_event_callbacks(timer, &callbacks, NULL));

    gptimer_alarm_config_t alarm_config = {
        .alarm_count = config->interval_ticks,
        .reload_count = 0,
        .flags.auto_reload_on_alarm = true
    };

    ESP_ERROR_CHECK(gptimer_set_alarm_action(timer, &alarm_config));

    ESP_ERROR_CHECK(gptimer_enable(timer));

    ESP_ERROR_CHECK(gptimer_start(timer));

    ESP_LOGI(TAG, "Periodic timer started");
    ESP_LOGI(TAG, "Temperature sampling every 2 seconds");

    return ESP_OK;
}

void sensor_sampling_run(void)
{
    uint32_t event;
    float temperature;

    while (1)
    {
        if (xQueueReceive(timer_queue, &event, portMAX_DELAY))
        {
            ESP_ERROR_CHECK(
                temperature_sensor_get_celsius(temp_handle, &temperature)
            );

            ESP_LOGI(TAG, "Internal Temperature: %.2f C", temperature);
        }
    }
}