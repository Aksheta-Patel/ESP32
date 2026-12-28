#ifndef INPUT_CAPTURE_H
#define INPUT_CAPTURE_H

#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"

#define CAPTURE_GPIO GPIO_NUM_4
#define CAPTURE_GROUP 0
#define CAPTURE_QUEUE_LENGTH 10

typedef struct
{
    int gpio_num;
} capture_config_t;

esp_err_t input_capture_init(const capture_config_t *config);

void input_capture_run(void);

#endif