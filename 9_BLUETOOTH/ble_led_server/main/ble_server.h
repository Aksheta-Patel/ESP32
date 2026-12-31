#ifndef BLE_SERVER_H
#define BLE_SERVER_H

#include <stdint.h>
#include "driver/gpio.h"

// Project configuration macros
#define BLE_DEVICE_NAME       "BLE-Server"

#define LED_GPIO              GPIO_NUM_2

#define BLE_SERVICE_UUID      0xFFF0
#define BLE_READ_UUID         0xFEF4
#define BLE_WRITE_UUID        0xDEAD

// Structure to pass BLE configuration
typedef struct
{
    gpio_num_t led_gpio;
    const char *device_name;

} ble_server_config_t;

// BLE initialization function
void ble_server_init(const ble_server_config_t *config);

#endif