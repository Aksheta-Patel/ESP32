#ifndef RGB_LED_H
#define RGB_LED_H

#include <stdint.h>
#include "esp_err.h"

// Onboard RGB LED GPIO
#define RGB_LED_GPIO       48

// Number of onboard LEDs
#define RGB_LED_COUNT      1

// Delay between colour changes
#define COLOR_DELAY_MS    2000

// RMT resolution
#define RMT_RESOLUTION_HZ 10000000

// RGB colour structure
typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;

} color_t;

// Function declarations
esp_err_t rgb_led_init(void);

esp_err_t rgb_led_set_color(const color_t *color);

esp_err_t rgb_led_off(void);

#endif