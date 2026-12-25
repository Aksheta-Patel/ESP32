#ifndef GPTIMER_LED_H
#define GPTIMER_LED_H

#include <stdint.h>
#include "driver/gpio.h"
#include "esp_err.h"

// Macros
#define LED_PIN GPIO_NUM_2
#define TIMER_RESOLUTION 1000000
#define TIMER_INTERVAL 1000000
#define QUEUE_LENGTH 10

// Configuration structure
typedef struct
{
    gpio_num_t led_pin;
    uint32_t resolution_hz;
    uint64_t interval_ticks;
} led_timer_config_t;

// Function declarations
esp_err_t gptimer_led_init(const led_timer_config_t *config);

void gptimer_led_run(void);

#endif