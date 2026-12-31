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

static const char *TAG = "BLE_SERVER";

static uint8_t ble_addr_type;

static ble_server_config_t server_config;

// READ callback
static int device_read(uint16_t conn_handle,
                       uint16_t attr_handle,
                       struct ble_gatt_access_ctxt *ctxt,
                       void *arg)
{
    char data[] = "Hello from ESP32";

    os_mbuf_append(ctxt->om, data, strlen(data));

    ESP_LOGI(TAG, "READ request received");

    return 0;
}

// WRITE callback
static int device_write(uint16_t conn_handle,
                        uint16_t attr_handle,
                        struct ble_gatt_access_ctxt *ctxt,
                        void *arg)
{
    char data[20];

    int len = OS_MBUF_PKTLEN(ctxt->om);

    if (len >= sizeof(data))
    {
        return 0;
    }

    os_mbuf_copydata(ctxt->om, 0, len, data);

    data[len] = '\0';

    if (strcmp(data, "LED ON") == 0)
    {
        gpio_set_level(server_config.led_gpio, 1);

        ESP_LOGI(TAG, "LED ON");
    }
    else if (strcmp(data, "LED OFF") == 0)
    {
        gpio_set_level(server_config.led_gpio, 0);

        ESP_LOGI(TAG, "LED OFF");
    }
    else
    {
        ESP_LOGI(TAG, "Received: %s", data);
    }

    return 0;
}

// BLE service and characteristics
static const struct ble_gatt_svc_def gatt_services[] =
{
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,

        .uuid = BLE_UUID16_DECLARE(BLE_SERVICE_UUID),

        .characteristics = (struct ble_gatt_chr_def[])
        {
            {
                .uuid = BLE_UUID16_DECLARE(BLE_READ_UUID),

                .flags = BLE_GATT_CHR_F_READ,

                .access_cb = device_read
            },

            {
                .uuid = BLE_UUID16_DECLARE(BLE_WRITE_UUID),

                .flags = BLE_GATT_CHR_F_WRITE,

                .access_cb = device_write
            },

            {0}
        }
    },

    {0}
};

// Function declaration
static void ble_app_advertise(void);

// Handle BLE events
static int ble_gap_event(struct ble_gap_event *event, void *arg)
{
    switch (event->type)
    {
        case BLE_GAP_EVENT_CONNECT:

            if (event->connect.status == 0)
            {
                ESP_LOGI(TAG, "Phone connected");
            }
            else
            {
                ESP_LOGI(TAG, "Connection failed");

                ble_app_advertise();
            }

            break;

        case BLE_GAP_EVENT_DISCONNECT:

            ESP_LOGI(TAG, "Phone disconnected");

            ble_app_advertise();

            break;

        case BLE_GAP_EVENT_ADV_COMPLETE:

            ble_app_advertise();

            break;

        default:
            break;
    }

    return 0;
}

// Start BLE advertising
static void ble_app_advertise(void)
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

    ble_gap_adv_start(
        ble_addr_type,
        NULL,
        BLE_HS_FOREVER,
        &params,
        ble_gap_event,
        NULL
    );

    ESP_LOGI(TAG, "Advertising started");
}

// BLE synchronization callback
static void ble_app_on_sync(void)
{
    ble_hs_id_infer_auto(0, &ble_addr_type);

    ble_app_advertise();
}

// NimBLE host task
static void host_task(void *param)
{
    nimble_port_run();

    nimble_port_freertos_deinit();
}

// Initialize BLE server
void ble_server_init(const ble_server_config_t *config)
{
    // Copy configuration structure
    server_config = *config;

    // Configure LED GPIO
    gpio_set_direction(server_config.led_gpio, GPIO_MODE_OUTPUT);

    gpio_set_level(server_config.led_gpio, 0);

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());

        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    // Initialize NimBLE
    ESP_ERROR_CHECK(nimble_port_init());

    // Set BLE device name
    ble_svc_gap_device_name_set(server_config.device_name);

    // Initialize GAP and GATT
    ble_svc_gap_init();

    ble_svc_gatt_init();

    // Register GATT services
    ble_gatts_count_cfg(gatt_services);

    ble_gatts_add_svcs(gatt_services);

    // Set synchronization callback
    ble_hs_cfg.sync_cb = ble_app_on_sync;

    // Start NimBLE host task
    nimble_port_freertos_init(host_task);

    ESP_LOGI(TAG, "BLE server initialized");
}