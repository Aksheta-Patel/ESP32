#ifndef SYSTEM_TIMER_H
#define SYSTEM_TIMER_H

#include <stdint.h>
#include "esp_err.h"

// Timer configuration macros
#define TIMER_INTERVAL 1000000
#define TIMER_RUN_TIME 5000

// Structure to store timer configuration
typedef struct
{
    uint64_t interval;
    uint32_t run_time;
} timer_config_t;

// Function declarations
esp_err_t periodic_timer_start(const timer_config_t *config);

void periodic_timer_stop(void);

#endif