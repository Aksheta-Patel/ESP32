#include "input_capture.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"

#define PWM_GPIO GPIO_NUM_5
#define PWM_FREQUENCY 100
#define PWM_DUTY 512

void app_main(void)
{
    capture_config_t config = {
        .gpio_num = CAPTURE_GPIO
    };

    ESP_LOGI("MAIN", "Starting Input Capture");

    ESP_ERROR_CHECK(input_capture_init(&config));

    ledc_timer_config_t pwm_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .freq_hz = PWM_FREQUENCY,
        .clk_cfg = LEDC_AUTO_CLK
    };

    ESP_ERROR_CHECK(ledc_timer_config(&pwm_timer));

    ledc_channel_config_t pwm_channel = {
        .gpio_num = PWM_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = PWM_DUTY,
        .hpoint = 0
    };

    ESP_ERROR_CHECK(ledc_channel_config(&pwm_channel));

    ESP_LOGI("MAIN", "100 Hz PWM started on GPIO 5");

    input_capture_run();
}