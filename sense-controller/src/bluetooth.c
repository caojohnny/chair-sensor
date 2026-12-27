#include "bluetooth.h"

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>

#define NUS_SERVICE_UUID_VAL BT_UUID_128_ENCODE(0x6e400001, 0xb5a3, 0xf393, 0xe0a9, 0xe50e24dcca9e)
#define NUS_RX_CHAR_UUID_VAL BT_UUID_128_ENCODE(0x6e400002, 0xb5a3, 0xf393, 0xe0a9, 0xe50e24dcca9e)
#define NUS_TX_CHAR_UUID_VAL BT_UUID_128_ENCODE(0x6e400003, 0xb5a3, 0xf393, 0xe0a9, 0xe50e24dcca9e)

#define NUS_SERVICE_UUID BT_UUID_DECLARE_128(NUS_SERVICE_UUID_VAL)
#define NUS_RX_CHAR_UUID BT_UUID_DECLARE_128(NUS_RX_CHAR_UUID_VAL)
#define NUS_TX_CHAR_UUID BT_UUID_DECLARE_128(NUS_TX_CHAR_UUID_VAL)

static struct bt_conn *curr_conn;
static bool notify_enabled;

static ssize_t rx_write_cb(struct bt_conn *conn,
        const struct bt_gatt_attr *attr,
        const void *buf,
        uint16_t len,
        uint16_t offset,
        uint8_t flags)
{
    return len;
}

static void on_tx_ccc_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    notify_enabled = value == BT_GATT_CCC_NOTIFY;
}

BT_GATT_SERVICE_DEFINE(nus_svc,
        BT_GATT_PRIMARY_SERVICE(NUS_SERVICE_UUID),
        BT_GATT_CHARACTERISTIC(NUS_RX_CHAR_UUID,
        BT_GATT_CHRC_WRITE | BT_GATT_CHRC_WRITE_WITHOUT_RESP, BT_GATT_PERM_WRITE, NULL, rx_write_cb, NULL),
        BT_GATT_CHARACTERISTIC(NUS_TX_CHAR_UUID, BT_GATT_CHRC_NOTIFY, BT_GATT_PERM_NONE, NULL, NULL, NULL),
        BT_GATT_CCC(on_tx_ccc_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

static const struct bt_data adv_data[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA_BYTES(BT_DATA_UUID128_ALL, NUS_SERVICE_UUID_VAL),
};

static const struct bt_data scan_rsp_data[] = {
    BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

static bool start_adv(void)
{
    int rc = bt_le_adv_start(BT_LE_ADV_CONN_FAST_2,
            adv_data,
            ARRAY_SIZE(adv_data),
            scan_rsp_data,
            ARRAY_SIZE(scan_rsp_data));

    return rc == 0;
}

static void connected_cb(struct bt_conn *conn, uint8_t err)
{
    if (err)
    {
        if (!curr_conn)
        {
            start_adv();
        }

        return;
    }

    if (curr_conn)
    {
        bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);

        return;
    }

    curr_conn = bt_conn_ref(conn);
    notify_enabled = false;
}

static void disconnected_cb(struct bt_conn *conn, uint8_t reason)
{
    if (curr_conn == conn)
    {
        bt_conn_unref(curr_conn);
        curr_conn = NULL;
        notify_enabled = false;
    }
}

static void recycled_cb(void)
{
    if (!curr_conn)
    {
        start_adv();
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

    return start_adv();
}

bool bt_send_state(enum BtLogicState state)
{
    if (!curr_conn || !notify_enabled)
    {
        return false;
    }

    uint8_t ch;
    switch (state)
    {
        case BT_STATE_HIGH:
            ch = 'H';
            break;
        case BT_STATE_LOW:
            ch = 'L';
            break;
        default:
            return false;
    }

    int rc = bt_gatt_notify(curr_conn, &nus_svc.attrs[4], &ch, sizeof(ch));
    return rc == 0;
}
