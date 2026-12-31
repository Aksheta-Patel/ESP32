#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ble_server.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "BLE_SERVER";

static uint8_t addr_type;
static uint16_t conn_handle = BLE_HS_CONN_HANDLE_NONE;
static uint16_t sensor_handle;

static int read_sensor(void)
{
    return rand() % 100;
}

static int device_read(uint16_t conn_handle,
                       uint16_t attr_handle,
                       struct ble_gatt_access_ctxt *ctxt,
                       void *arg)
{
    char data[20];

    snprintf(data, sizeof(data), "Sensor: %d", read_sensor());

    os_mbuf_append(ctxt->om, data, strlen(data));

    return 0;
}

static const struct ble_gatt_svc_def services[] =
{
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(0xFFF0),

        .characteristics = (struct ble_gatt_chr_def[])
        {
            {
                .uuid = BLE_UUID16_DECLARE(0xFEF4),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .access_cb = device_read,
                .val_handle = &sensor_handle
            },
            { 0 }
        }
    },
    { 0 }
};

static void advertise(void);

static int gap_event(struct ble_gap_event *event, void *arg)
{
    if (event->type == BLE_GAP_EVENT_CONNECT)
    {
        if (event->connect.status == 0)
        {
            conn_handle = event->connect.conn_handle;
            ESP_LOGI(TAG, "Phone connected");
        }
        else
        {
            advertise();
        }
    }

    else if (event->type == BLE_GAP_EVENT_DISCONNECT)
    {
        conn_handle = BLE_HS_CONN_HANDLE_NONE;
        ESP_LOGI(TAG, "Phone disconnected");
        advertise();
    }

    else if (event->type == BLE_GAP_EVENT_ADV_COMPLETE)
    {
        advertise();
    }

    return 0;
}

static void advertise(void)
{
    struct ble_hs_adv_fields fields = {0};

    const char *name = ble_svc_gap_device_name();

    fields.name = (uint8_t *)name;
    fields.name_len = strlen(name);
    fields.name_is_complete = 1;

    ble_gap_adv_set_fields(&fields);

    struct ble_gap_adv_params params = {0};

    params.conn_mode = BLE_GAP_CONN_MODE_UND;
    params.disc_mode = BLE_GAP_DISC_MODE_GEN;

    ble_gap_adv_start(addr_type, NULL, BLE_HS_FOREVER,
                      &params, gap_event, NULL);

    ESP_LOGI(TAG, "Advertising started");
}

static void ble_sync(void)
{
    ble_hs_id_infer_auto(0, &addr_type);
    advertise();
}

static void host_task(void *param)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static void send_notification(void)
{
    if (conn_handle == BLE_HS_CONN_HANDLE_NONE)
        return;

    char data[20];

    int value = read_sensor();

    snprintf(data, sizeof(data), "Sensor: %d", value);

    struct os_mbuf *om = ble_hs_mbuf_from_flat(data, strlen(data));

    if (om != NULL)
    {
        int ret = ble_gatts_notify_custom(conn_handle, sensor_handle, om);

        if (ret == 0)
            ESP_LOGI(TAG, "Notification: %d", value);
        else
            ESP_LOGE(TAG, "Notification error: %d", ret);
    }
}

void notify_task(void *param)
{
    while (1)
    {
        send_notification();
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void ble_server_init(void)
{
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(nimble_port_init());

    ble_svc_gap_device_name_set("BLE-Server");

    ble_svc_gap_init();
    ble_svc_gatt_init();

    ble_gatts_count_cfg(services);
    ble_gatts_add_svcs(services);

    ble_hs_cfg.sync_cb = ble_sync;

    nimble_port_freertos_init(host_task);

    ESP_LOGI(TAG, "BLE server ready");
}