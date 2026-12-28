#include "input_capture.h"

#include "driver/mcpwm_cap.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <stdbool.h>

static const char *TAG = "INPUT_CAPTURE";

// Handles for capture timer and channel
static mcpwm_cap_timer_handle_t capture_timer;
static mcpwm_cap_channel_handle_t capture_channel;

// Queue to transfer captured values from ISR to task
static QueueHandle_t capture_queue;

// Store actual timer resolution
static uint32_t timer_resolution = 0;

// Callback executes when a rising edge is captured
static bool capture_callback(
    mcpwm_cap_channel_handle_t channel,
    const mcpwm_capture_event_data_t *event,
    void *user_data)
{
    uint32_t captured_value = event->cap_value;

    BaseType_t high_task_woken = pdFALSE;

    // Send captured timer value to the queue
    xQueueSendFromISR(
        capture_queue,
        &captured_value,
        &high_task_woken
    );

    return high_task_woken == pdTRUE;
}

// Initialize input capture
esp_err_t input_capture_init(const capture_config_t *config)
{
    // Create queue
    capture_queue = xQueueCreate(
        CAPTURE_QUEUE_LENGTH,
        sizeof(uint32_t)
    );

    if (capture_queue == NULL)
    {
        return ESP_ERR_NO_MEM;
    }

    // Configure capture timer
    mcpwm_capture_timer_config_t timer_config = {
        .group_id = CAPTURE_GROUP,
        .clk_src = MCPWM_CAPTURE_CLK_SRC_DEFAULT,
        .resolution_hz = 0
    };

    // Create capture timer
    ESP_ERROR_CHECK(
        mcpwm_new_capture_timer(
            &timer_config,
            &capture_timer
        )
    );

    // Get actual timer resolution
    ESP_ERROR_CHECK(
        mcpwm_capture_timer_get_resolution(
            capture_timer,
            &timer_resolution
        )
    );

    // Configure capture GPIO
    mcpwm_capture_channel_config_t channel_config = {
        .gpio_num = config->gpio_num,
        .prescale = 1,
        .flags.pos_edge = true,
        .flags.neg_edge = false
    };

    // Create capture channel
    ESP_ERROR_CHECK(
        mcpwm_new_capture_channel(
            capture_timer,
            &channel_config,
            &capture_channel
        )
    );

    // Register callback
    mcpwm_capture_event_callbacks_t callbacks = {
        .on_cap = capture_callback
    };

    ESP_ERROR_CHECK(
        mcpwm_capture_channel_register_event_callbacks(
            capture_channel,
            &callbacks,
            NULL
        )
    );

    // Enable capture channel and timer
    ESP_ERROR_CHECK(
        mcpwm_capture_channel_enable(capture_channel)
    );

    ESP_ERROR_CHECK(
        mcpwm_capture_timer_enable(capture_timer)
    );

    // Start capture timer
    ESP_ERROR_CHECK(
        mcpwm_capture_timer_start(capture_timer)
    );

    ESP_LOGI(TAG, "Input capture started");
    ESP_LOGI(TAG, "GPIO: %d", config->gpio_num);
    ESP_LOGI(TAG, "Timer resolution: %lu Hz",
             (unsigned long)timer_resolution);

    return ESP_OK;
}

// Calculate period and frequency
void input_capture_run(void)
{
    uint32_t first_edge;
    uint32_t second_edge;

    while (1)
    {
        // Wait for first captured edge
        if (xQueueReceive(
                capture_queue,
                &first_edge,
                portMAX_DELAY))
        {
            // Wait for next captured edge
            if (xQueueReceive(
                    capture_queue,
                    &second_edge,
                    portMAX_DELAY))
            {
                // Calculate difference between two edges
                uint32_t period_ticks = second_edge - first_edge;

                if (period_ticks > 0)
                {
                    // Convert timer counts into seconds
                    float period_sec =
                        (float)period_ticks / timer_resolution;

                    // Calculate frequency
                    float frequency =
                        (float)timer_resolution / period_ticks;

                    ESP_LOGI(TAG, "Period: %.6f seconds",
                             period_sec);

                    ESP_LOGI(TAG, "Frequency: %.2f Hz",
                             frequency);
                }
            }
        }
    }
}