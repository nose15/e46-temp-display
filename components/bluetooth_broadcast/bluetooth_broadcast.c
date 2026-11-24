#include "bluetooth_broadcast.h"

#include "esp_err.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "host/ble_hs.h"
#include "host/ble_store.h"
#include "host/ble_uuid.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "os/os_mbuf.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#include <stdatomic.h>
#include <string.h>

static const char *LOGGING_TAG = "BLE";
static const char device_name[] = "E46 Temp";

static const ble_uuid16_t temp_svc_uuid = BLE_UUID16_INIT(0x181A);
static const ble_uuid16_t temp_chr_uuid = BLE_UUID16_INIT(0x2A6E);

static atomic_uint_fast8_t engine_temp = 0;
static atomic_bool host_ready = 0;
static uint8_t own_addr_type;
static uint16_t temp_value_handle;
static uint16_t subscriber = BLE_HS_CONN_HANDLE_NONE;
static struct ble_npl_event temp_update_event;

void ble_store_config_init(void);

static int gap_event(struct ble_gap_event *event, void *arg);

static int temp_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg) {
    (void)conn_handle;
    (void)attr_handle;
    (void)arg;

    if (ctxt->op != BLE_GATT_ACCESS_OP_READ_CHR) {
        return BLE_ATT_ERR_UNLIKELY;
    }

    int8_t temp_c = (int8_t)atomic_load(&engine_temp);
    int rc = os_mbuf_append(ctxt->om, &temp_c, sizeof(temp_c));
    return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static const struct ble_gatt_svc_def gatt_services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &temp_svc_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]){
            {
                .uuid = &temp_chr_uuid.u,
                .access_cb = temp_chr_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &temp_value_handle,
            },
            { 0 },
        },
    },
    { 0 },
};

static void start_advertising(void) {
    struct ble_hs_adv_fields fields = { 0 };
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.name = (uint8_t *)device_name;
    fields.name_len = strlen(device_name);
    fields.name_is_complete = 1;
    fields.uuids16 = &temp_svc_uuid;
    fields.num_uuids16 = 1;
    fields.uuids16_is_complete = 1;

    int rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(LOGGING_TAG, "failed to set advertising data, error %d", rc);
        return;
    }

    struct ble_gap_adv_params adv_params = { 0 };
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;

    rc = ble_gap_adv_start(own_addr_type, NULL, BLE_HS_FOREVER, &adv_params, gap_event, NULL);
    if (rc != 0 && rc != BLE_HS_EALREADY) {
        ESP_LOGE(LOGGING_TAG, "failed to start advertising, error %d", rc);
        return;
    }

    ESP_LOGI(LOGGING_TAG, "advertising started");
}

static void notify_temp(void) {
    if (subscriber == BLE_HS_CONN_HANDLE_NONE) {
        return;
    }

    int rc = ble_gatts_notify(subscriber, temp_value_handle);
    if (rc != 0) {
        ESP_LOGW(LOGGING_TAG, "failed to notify engine temp, error %d", rc);
        return;
    }

    ESP_LOGI(LOGGING_TAG, "engine temp %u C", (unsigned)atomic_load(&engine_temp));
}

static inline int on_gap_connect(struct ble_gap_event *event) {
    if (event->connect.status != 0) {
        ESP_LOGW(LOGGING_TAG, "connection failed, status %d", event->connect.status);
        start_advertising();
    } else {
        ESP_LOGI(LOGGING_TAG, "connected, handle %d", event->connect.conn_handle);
    }
    return 0;
}

static inline int on_gap_disconnect(struct ble_gap_event *event) {
    ESP_LOGI(LOGGING_TAG, "disconnected, reason %d", event->disconnect.reason);
    subscriber = BLE_HS_CONN_HANDLE_NONE;
    start_advertising();
    return 0;
}

static inline int on_gap_subscribe(struct ble_gap_event *event) {
    if (event->subscribe.attr_handle != temp_value_handle) {
        return 0;
    }
    if (event->subscribe.cur_notify) {
        subscriber = event->subscribe.conn_handle;
        ESP_LOGI(LOGGING_TAG, "subscribed to engine temp");
        ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &temp_update_event);
    } else if (event->subscribe.conn_handle == subscriber) {
        subscriber = BLE_HS_CONN_HANDLE_NONE;
        ESP_LOGI(LOGGING_TAG, "unsubscribed from engine temp");
    }
    return 0;
}

static inline int on_gap_adv_complete(struct ble_gap_event *event) {
    (void)event;
    start_advertising();
    return 0;
}

static int gap_event(struct ble_gap_event *event, void *arg) {
    (void)arg;

    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        return on_gap_connect(event);
    case BLE_GAP_EVENT_DISCONNECT:
        return on_gap_disconnect(event);
    case BLE_GAP_EVENT_SUBSCRIBE:
        return on_gap_subscribe(event);
    case BLE_GAP_EVENT_ADV_COMPLETE:
        return on_gap_adv_complete(event);
    default:
        return 0;
    }
}

static void on_temp_update(struct ble_npl_event *event) {
    (void)event;
    notify_temp();
}

static void on_stack_reset(int reason) {
    atomic_store(&host_ready, 0);
    subscriber = BLE_HS_CONN_HANDLE_NONE;
    ESP_LOGE(LOGGING_TAG, "nimble stack reset, reason %d", reason);
}

static void on_stack_sync(void) {
    int rc = ble_hs_util_ensure_addr(0);
    if (rc != 0) {
        ESP_LOGE(LOGGING_TAG, "no bluetooth address, error %d", rc);
        return;
    }

    rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if (rc != 0) {
        ESP_LOGE(LOGGING_TAG, "failed to infer address type, error %d", rc);
        return;
    }

    uint8_t addr[6] = { 0 };
    if (ble_hs_id_copy_addr(own_addr_type, addr, NULL) == 0) {
        ESP_LOGI(LOGGING_TAG, "address %02X:%02X:%02X:%02X:%02X:%02X", addr[5], addr[4], addr[3], addr[2], addr[1], addr[0]);
    }

    atomic_store(&host_ready, true);
    start_advertising();
}

static void nimble_host_task(void *param) {
    (void)param;
    nimble_port_run();
    vTaskDelete(NULL);
}

static void init_nvs(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
}

static void init_gatt(void) {
    ble_svc_gatt_init();

    int rc = ble_gatts_count_cfg(gatt_services);
    if (rc != 0) {
        ESP_LOGE(LOGGING_TAG, "failed to count gatt services, error %d", rc);
        ESP_ERROR_CHECK(ESP_FAIL);
    }

    rc = ble_gatts_add_svcs(gatt_services);
    if (rc != 0) {
        ESP_LOGE(LOGGING_TAG, "failed to add gatt services, error %d", rc);
        ESP_ERROR_CHECK(ESP_FAIL);
    }
}

void bluetooth_broadcast_init(void) {
    init_nvs();
    ESP_ERROR_CHECK(nimble_port_init());
    ble_npl_event_init(&temp_update_event, on_temp_update, NULL);

#if CONFIG_BT_NIMBLE_GAP_SERVICE
    ble_svc_gap_init();
    int name_rc = ble_svc_gap_device_name_set(device_name);
    if (name_rc != 0) {
        ESP_LOGE(LOGGING_TAG, "failed to set gap name, error %d", name_rc);
    }
#endif

    init_gatt();

    ble_hs_cfg.reset_cb = on_stack_reset;
    ble_hs_cfg.sync_cb = on_stack_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_store_config_init();

    BaseType_t created = xTaskCreate(nimble_host_task, "nimble_host", NIMBLE_HS_STACK_SIZE, NULL, 5, NULL);
    ESP_ERROR_CHECK(created == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}

void bluetooth_broadcast_set_engine_temp(uint8_t temp_c) {
    uint8_t previous = atomic_exchange(&engine_temp, temp_c);
    if (previous == temp_c || !atomic_load(&host_ready)) {
        return;
    }

    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &temp_update_event);
}
