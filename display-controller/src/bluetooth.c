#include "bluetooth.h"

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/logging/log.h>

#define TARGET_DEVICE_NAME "[CS] Sense"

#define NUS_SERVICE_UUID_VAL BT_UUID_128_ENCODE(0x6e400001, 0xb5a3, 0xf393, 0xe0a9, 0xe50e24dcca9e)
#define NUS_TX_CHAR_UUID_VAL BT_UUID_128_ENCODE(0x6e400003, 0xb5a3, 0xf393, 0xe0a9, 0xe50e24dcca9e)

static struct bt_uuid_128 nus_svc_uuid = BT_UUID_INIT_128(NUS_SERVICE_UUID_VAL);
static struct bt_uuid_128 nus_tx_uuid = BT_UUID_INIT_128(NUS_TX_CHAR_UUID_VAL);
static struct bt_uuid_16 ccc_uuid = BT_UUID_INIT_16(BT_UUID_GATT_CCC_VAL);

static struct bt_conn *curr_conn;
static uint16_t tx_handle;
static uint16_t tx_ccc_handle;
static bool notify_subscribed;
static enum BtLogicState last_state = BT_STATE_HIGH;

static struct bt_gatt_discover_params discover_params;
static struct bt_gatt_subscribe_params sub_params;

LOG_MODULE_REGISTER(bluetooth);

static bool start_scan(void);

static uint8_t notify_cb(struct bt_conn *conn,
        struct bt_gatt_subscribe_params *params,
        const void *data,
        uint16_t length)
{
    if (!data)
    {
        params->value_handle = 0U;
        notify_subscribed = false;

        return BT_GATT_ITER_STOP;
    }

    if (length > 0)
    {
        const uint8_t *bytes = data;
        switch (bytes[0])
        {
            case 'H':
                last_state = BT_STATE_HIGH;
                break;
            case 'L':
                last_state = BT_STATE_LOW;
                break;
            default:
                break;
        }
    }

    return BT_GATT_ITER_CONTINUE;
}

static uint8_t discover_cb(struct bt_conn *conn,
        const struct bt_gatt_attr *attr,
        struct bt_gatt_discover_params *params)
{
    int rc;

    if (!attr)
    {
        memset(params, 0, sizeof(*params));

        return BT_GATT_ITER_STOP;
    }

    if (bt_uuid_cmp(discover_params.uuid, &nus_svc_uuid.uuid) == 0)
    {
        discover_params.uuid = &nus_tx_uuid.uuid;
        discover_params.start_handle = attr->handle + 1;
        discover_params.type = BT_GATT_DISCOVER_CHARACTERISTIC;

        rc = bt_gatt_discover(conn, &discover_params);
        if (rc)
        {
            memset(params, 0, sizeof(*params));
        }

        return BT_GATT_ITER_STOP;
    }

    if (bt_uuid_cmp(discover_params.uuid, &nus_tx_uuid.uuid) == 0)
    {
        tx_handle = bt_gatt_attr_value_handle(attr);

        discover_params.uuid = &ccc_uuid.uuid;
        discover_params.start_handle = attr->handle + 2;
        discover_params.type = BT_GATT_DISCOVER_DESCRIPTOR;

        rc = bt_gatt_discover(conn, &discover_params);
        if (rc)
        {
            memset(params, 0, sizeof(*params));
        }

        return BT_GATT_ITER_STOP;
    }

    if (bt_uuid_cmp(discover_params.uuid, &ccc_uuid.uuid) == 0)
    {
        tx_ccc_handle = attr->handle;

        sub_params.notify = notify_cb;
        sub_params.value = BT_GATT_CCC_NOTIFY;
        sub_params.value_handle = tx_handle;
        sub_params.ccc_handle = tx_ccc_handle;

        rc = bt_gatt_subscribe(conn, &sub_params);
        if (rc == 0 || rc == -EALREADY)
        {
            notify_subscribed = true;
        }

        return BT_GATT_ITER_STOP;
    }

    return BT_GATT_ITER_STOP;
}

static void start_discovery(struct bt_conn *conn)
{
    tx_handle = 0;
    tx_ccc_handle = 0;
    notify_subscribed = false;

    discover_params.uuid = &nus_svc_uuid.uuid;
    discover_params.func = discover_cb;
    discover_params.start_handle = BT_ATT_FIRST_ATTRIBUTE_HANDLE;
    discover_params.end_handle = BT_ATT_LAST_ATTRIBUTE_HANDLE;
    discover_params.type = BT_GATT_DISCOVER_PRIMARY;

    bt_gatt_discover(conn, &discover_params);
}

static bool parse_ad_name_cb(struct bt_data *data, void *user_data)
{
    bool *name_matched = user_data;

    if (data->type == BT_DATA_NAME_COMPLETE || data->type == BT_DATA_NAME_SHORTENED)
    {
        if (data->data_len == strlen(TARGET_DEVICE_NAME) &&
                memcmp(data->data, TARGET_DEVICE_NAME, data->data_len) == 0)
        {
            *name_matched = true;

            return false;
        }
    }

    return true;
}

static void device_found_cb(const bt_addr_le_t *addr,
        int8_t rssi,
        uint8_t type,
        struct net_buf_simple *ad)
{
    if (curr_conn)
    {
        return;
    }

    if (type != BT_GAP_ADV_TYPE_ADV_IND &&
            type != BT_GAP_ADV_TYPE_ADV_DIRECT_IND &&
            type != BT_GAP_ADV_TYPE_SCAN_RSP)
    {
        return;
    }

    bool name_matched = false;
    bt_data_parse(ad, parse_ad_name_cb, &name_matched);

    if (!name_matched)
    {
        return;
    }

    if (bt_le_scan_stop())
    {
        return;
    }

    int rc = bt_conn_le_create(addr,
            BT_CONN_LE_CREATE_CONN,
            BT_LE_CONN_PARAM_DEFAULT,
            &curr_conn);
    if (rc)
    {
        curr_conn = NULL;
        start_scan();
    }
}

static bool start_scan(void)
{
    int rc = bt_le_scan_start(BT_LE_SCAN_ACTIVE, device_found_cb);

    return rc == 0;
}

static void connected_cb(struct bt_conn *conn, uint8_t err)
{
    if (err)
    {
        if (curr_conn)
        {
            bt_conn_unref(curr_conn);
            curr_conn = NULL;
        }

        start_scan();

        return;
    }

    if (conn != curr_conn)
    {
        return;
    }

    start_discovery(conn);

    LOG_INF("connected");
}

static void disconnected_cb(struct bt_conn *conn, uint8_t reason)
{
    if (curr_conn == conn)
    {
        bt_conn_unref(curr_conn);
        curr_conn = NULL;
        notify_subscribed = false;
        tx_handle = 0;
        tx_ccc_handle = 0;

        LOG_INF("disconnected");
    }
}

static void recycled_cb(void)
{
    if (!curr_conn)
    {
        start_scan();
    }
}

BT_CONN_CB_DEFINE(bt_conn_cbs) = {
    .connected = connected_cb,
    .disconnected = disconnected_cb,
    .recycled = recycled_cb,
};

bool bt_uart_init(void)
{
    int rc = bt_enable(NULL);
    if (rc)
    {
        return false;
    }

    return start_scan();
}

enum BtLogicState bt_get_last_state(void)
{
    return last_state;
}

