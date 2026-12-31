#include "ble_server.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    ble_server_init();

    xTaskCreate(notify_task, "notify_task", 4096, NULL, 5, NULL);
}