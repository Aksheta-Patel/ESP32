#include "ble_server.h"

void app_main(void)
{
    // Create BLE configuration structure
    ble_server_config_t config =
    {
        .led_gpio = LED_GPIO,
        .device_name = BLE_DEVICE_NAME
    };

    // Initialize BLE server
    ble_server_init(&config);
}