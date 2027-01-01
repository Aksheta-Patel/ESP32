#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "esp_log.h"
#include "esp_err.h"
#include "nvs_flash.h"

#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "os/os_mbuf.h"

#include "ble_client.h"

#define SERVER_NAME  "BLE-Server"
#define SERVICE_UUID 0xFFF0
#define READ_UUID    0xFEF4
#define WRITE_UUID   0xDEAD
#define CCCD_UUID    0x2902

static const char *TAG = "BLE_CLIENT";

static uint8_t own_addr_type;
static uint16_t service_start, service_end;
static uint16_t read_handle, write_handle, notify_handle, cccd_handle;

static bool service_found;
static bool notify_supported;

static int ble_gap_event(struct ble_gap_event *event, void *arg);

/* Start BLE scanning */
static void start_scan(void)
{
    struct ble_gap_disc_params params = {0};

    params.passive = 1;
    params.filter_duplicates = 1;

    ESP_LOGI(TAG, "Scanning for BLE server");

    int result = ble_gap_disc(
        own_addr_type,
        BLE_HS_FOREVER,
        &params,
        ble_gap_event,
        NULL
    );

    if (result != 0)
        ESP_LOGE(TAG, "Scan failed: %d", result);
}

/* Read response */
static int read_callback(uint16_t conn,
                         const struct ble_gatt_error *error,
                         struct ble_gatt_attr *attr,
                         void *arg)
{
    if (error->status == 0)
    {
        char value[100] = {0};
        uint16_t len = OS_MBUF_PKTLEN(attr->om);

        if (len >= sizeof(value))
            len = sizeof(value) - 1;

        os_mbuf_copydata(attr->om, 0, len, value);

        ESP_LOGI(TAG, "Read value: %s", value);
    }
    else
    {
        ESP_LOGE(TAG, "Read failed");
    }

    return 0;
}

/* Write response */
static int write_callback(uint16_t conn,
                          const struct ble_gatt_error *error,
                          struct ble_gatt_attr *attr,
                          void *arg)
{
    if (error->status == 0)
        ESP_LOGI(TAG, "Write successful");
    else
        ESP_LOGE(TAG, "Write failed");

    return 0;
}

/* Notification subscription response */
static int notify_callback(uint16_t conn,
                           const struct ble_gatt_error *error,
                           struct ble_gatt_attr *attr,
                           void *arg)
{
    if (error->status == 0)
        ESP_LOGI(TAG, "Notifications enabled");
    else
        ESP_LOGE(TAG, "Notification subscription failed");

    return 0;
}

/* Find CCCD and enable notifications */
static int descriptor_callback(uint16_t conn,
                               const struct ble_gatt_error *error,
                               uint16_t chr_handle,
                               const struct ble_gatt_dsc *descriptor,
                               void *arg)
{
    if (error->status == 0)
    {
        if (ble_uuid_u16(&descriptor->uuid.u) == CCCD_UUID)
            cccd_handle = descriptor->handle;

        return 0;
    }

    if (error->status == BLE_HS_EDONE)
    {
        if (cccd_handle != 0)
        {
            uint8_t value[2] = {1, 0};

            ESP_LOGI(TAG, "Enabling notifications");

            ble_gattc_write_flat(
                conn,
                cccd_handle,
                value,
                sizeof(value),
                notify_callback,
                NULL
            );
        }
        else
        {
            ESP_LOGI(TAG, "CCCD not found");
        }
    }

    return 0;
}

/* Characteristic discovery */
static int characteristic_callback(uint16_t conn,
                                   const struct ble_gatt_error *error,
                                   const struct ble_gatt_chr *chr,
                                   void *arg)
{
    if (error->status == 0)
    {
        uint16_t uuid = ble_uuid_u16(&chr->uuid.u);

        if (uuid == READ_UUID)
        {
            read_handle = chr->val_handle;
            ESP_LOGI(TAG, "Read characteristic found");

            if (chr->properties & BLE_GATT_CHR_PROP_NOTIFY)
            {
                notify_handle = chr->val_handle;
                notify_supported = true;

                ESP_LOGI(TAG, "Notify supported");
            }
        }

        if (uuid == WRITE_UUID)
        {
            write_handle = chr->val_handle;
            ESP_LOGI(TAG, "Write characteristic found");
        }

        return 0;
    }

    if (error->status == BLE_HS_EDONE)
    {
        ESP_LOGI(TAG, "Characteristic discovery completed");

        if (read_handle != 0)
        {
            ble_gattc_read(
                conn,
                read_handle,
                read_callback,
                NULL
            );
        }

        if (write_handle != 0)
        {
            char message[] = "LED ON";

            ble_gattc_write_flat(
                conn,
                write_handle,
                message,
                strlen(message),
                write_callback,
                NULL
            );
        }

        if (notify_supported)
        {
            cccd_handle = 0;

            ble_gattc_disc_all_dscs(
                conn,
                notify_handle + 1,
                service_end,
                descriptor_callback,
                NULL
            );
        }
    }

    return 0;
}

/* Service discovery */
static int service_callback(uint16_t conn,
                            const struct ble_gatt_error *error,
                            const struct ble_gatt_svc *service,
                            void *arg)
{
    if (error->status == 0)
    {
        if (ble_uuid_u16(&service->uuid.u) == SERVICE_UUID)
        {
            service_start = service->start_handle;
            service_end = service->end_handle;
            service_found = true;

            ESP_LOGI(TAG, "Required service found");
        }

        return 0;
    }

    if (error->status == BLE_HS_EDONE)
    {
        if (service_found)
        {
            ESP_LOGI(TAG, "Discovering characteristics");

            ble_gattc_disc_all_chrs(
                conn,
                service_start,
                service_end,
                characteristic_callback,
                NULL
            );
        }
        else
        {
            ESP_LOGI(TAG, "Service not found");
        }
    }

    return 0;
}

/* Start service discovery */
static void discover_services(uint16_t conn)
{
    service_found = false;
    notify_supported = false;

    read_handle = 0;
    write_handle = 0;
    notify_handle = 0;

    ESP_LOGI(TAG, "Discovering GATT services");

    int result = ble_gattc_disc_all_svcs(
        conn,
        service_callback,
        NULL
    );

    if (result != 0)
        ESP_LOGE(TAG, "Service discovery failed: %d", result);
}

/* BLE GAP event handler */
static int ble_gap_event(struct ble_gap_event *event, void *arg)
{
    switch (event->type)
    {
        case BLE_GAP_EVENT_DISC:
        {
            struct ble_hs_adv_fields fields = {0};

            int result = ble_hs_adv_parse_fields(
                &fields,
                event->disc.data,
                event->disc.length_data
            );

            if (result == 0 && fields.name != NULL)
            {
                if (fields.name_len == strlen(SERVER_NAME) &&
                    memcmp(fields.name, SERVER_NAME,
                           fields.name_len) == 0)
                {
                    ESP_LOGI(TAG, "BLE server found");

                    ble_gap_disc_cancel();

                    result = ble_gap_connect(
                        own_addr_type,
                        &event->disc.addr,
                        30000,
                        NULL,
                        ble_gap_event,
                        NULL
                    );

                    if (result != 0)
                    {
                        ESP_LOGE(TAG, "Connection failed: %d", result);
                        start_scan();
                    }
                }
            }

            return 0;
        }

        case BLE_GAP_EVENT_CONNECT:
        {
            if (event->connect.status == 0)
            {
                ESP_LOGI(TAG, "Connected to BLE server");

                discover_services(event->connect.conn_handle);
            }
            else
            {
                ESP_LOGE(TAG, "Connection failed");
                start_scan();
            }

            return 0;
        }

        case BLE_GAP_EVENT_DISCONNECT:
        {
            ESP_LOGI(TAG, "Disconnected from BLE server");

            start_scan();

            return 0;
        }

        case BLE_GAP_EVENT_NOTIFY_RX:
        {
            if (event->notify_rx.om != NULL)
            {
                char value[100] = {0};

                uint16_t len =
                    OS_MBUF_PKTLEN(event->notify_rx.om);

                if (len >= sizeof(value))
                    len = sizeof(value) - 1;

                os_mbuf_copydata(
                    event->notify_rx.om,
                    0,
                    len,
                    value
                );

                ESP_LOGI(TAG, "Notification: %s", value);
            }

            return 0;
        }

        default:
            return 0;
    }
}

/* BLE synchronization */
static void ble_sync_callback(void)
{
    int result = ble_hs_id_infer_auto(0, &own_addr_type);

    if (result == 0)
        start_scan();
    else
        ESP_LOGE(TAG, "Address configuration failed");
}

/* NimBLE host task */
static void ble_host_task(void *param)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

/* Initialize BLE client */
void ble_client_init(void)
{
    esp_err_t result = nvs_flash_init();

    if (result == ESP_ERR_NVS_NO_FREE_PAGES ||
        result == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        result = nvs_flash_init();
    }

    ESP_ERROR_CHECK(result);
    ESP_ERROR_CHECK(nimble_port_init());

    ble_hs_cfg.sync_cb = ble_sync_callback;

    ESP_LOGI(TAG, "BLE client initialized");

    nimble_port_freertos_init(ble_host_task);
}