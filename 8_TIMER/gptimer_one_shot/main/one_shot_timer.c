#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "esp_log.h"
#include "one_shot_timer.h"

static const char *TAG = "ONE_SHOT";

static QueueHandle_t timer_queue;
static gptimer_handle_t timer;

static gpio_num_t led_pin;

// Timer callback function
static bool timer_callback(gptimer_handle_t timer,
                           const gptimer_alarm_event_data_t *edata,
                           void *user_ctx)
{
    uint32_t event = 1;
    BaseType_t high_task_woken = pdFALSE;

    // Send event to queue
    xQueueSendFromISR(timer_queue, &event, &high_task_woken);

    return high_task_woken == pdTRUE;
}

// Initialize LED and one-shot timer
esp_err_t one_shot_timer_init(const one_shot_config_t *config)
{
    led_pin = config->led_pin;

    // Configure LED as output
    gpio_set_direction(led_pin, GPIO_MODE_OUTPUT);

    // Initially LED ON
    gpio_set_level(led_pin, 1);

    // Create queue
    timer_queue = xQueueCreate(QUEUE_LENGTH, sizeof(uint32_t));

    if (timer_queue == NULL)
    {
        return ESP_ERR_NO_MEM;
    }

    // Timer configuration
    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = config->resolution_hz
    };

    // Create timer
    esp_err_t ret = gptimer_new_timer(&timer_config, &timer);

    if (ret != ESP_OK)
    {
        return ret;
    }

    // Register callback
    gptimer_event_callbacks_t callbacks = {
        .on_alarm = timer_callback
    };

    ret = gptimer_register_event_callbacks(timer, &callbacks, NULL);

    if (ret != ESP_OK)
    {
        return ret;
    }

    // Configure one-shot alarm
    gptimer_alarm_config_t alarm_config = {
        .alarm_count = config->interval_ticks,
        .reload_count = 0,
        .flags.auto_reload_on_alarm = false
    };

    ret = gptimer_set_alarm_action(timer, &alarm_config);

    if (ret != ESP_OK)
    {
        return ret;
    }

    // Enable timer
    ret = gptimer_enable(timer);

    if (ret != ESP_OK)
    {
        return ret;
    }

    // Start timer
    ret = gptimer_start(timer);

    if (ret != ESP_OK)
    {
        return ret;
    }

    ESP_LOGI(TAG, "One-shot timer started");
    ESP_LOGI(TAG, "LED ON for 5 seconds");

    return ESP_OK;
}

// Wait for timer event and turn LED OFF
void one_shot_timer_run(void)
{
    uint32_t event;

    // Wait for timer event
    if (xQueueReceive(timer_queue, &event, portMAX_DELAY))
    {
        // Stop timer
        gptimer_stop(timer);

        // Turn LED OFF
        gpio_set_level(led_pin, 0);

        ESP_LOGI(TAG, "5 seconds completed");
        ESP_LOGI(TAG, "Timer stopped");
        ESP_LOGI(TAG, "LED OFF");
    }
}