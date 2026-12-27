#ifndef BLUETOOTH_H
#define BLUETOOTH_H

#include <stdbool.h>

enum BtLogicState
{
    BT_STATE_LOW = 0,
    BT_STATE_HIGH = 1
};

bool bt_uart_init(void);

bool bt_send_state(enum BtLogicState state);

#endif // BLUETOOTH_H

