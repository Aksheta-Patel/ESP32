#ifndef SENSOR_SAMPLING_H
#define SENSOR_SAMPLING_H

#include <stdint.h>
#include "esp_err.h"

#define TIMER_RESOLUTION 1000000
#define TIMER_INTERVAL 2000000
#define QUEUE_LENGTH 10

typedef struct
{
    uint32_t resolution_hz;
    uint64_t interval_ticks;
} sensor_config_t;

esp_err_t sensor_sampling_init(const sensor_config_t *config);

void sensor_sampling_run(void);

    #endif