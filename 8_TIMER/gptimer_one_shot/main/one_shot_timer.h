#ifndef ONE_SHOT_TIMER_H
#define ONE_SHOT_TIMER_H

#include <stdint.h>
#include "driver/gpio.h"
#include "esp_err.h"

// Macros
#define LED_PIN GPIO_NUM_2
#define TIMER_RESOLUTION 1000000
#define TIMER_INTERVAL 5000000
#define QUEUE_LENGTH 10

// Configuration structure
typedef struct
{
    gpio_num_t led_pin;
    uint32_t resolution_hz;
    uint64_t interval_ticks;
} one_shot_config_t;

// Function declarations
esp_err_t one_shot_timer_init(const one_shot_config_t *config);

void one_shot_timer_run(void);

#endif