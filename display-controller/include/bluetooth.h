#ifndef BLUETOOTH_H
#define BLUETOOTH_H

#include <stdbool.h>

enum BtLogicState
{
    BT_STATE_LOW = 0,
    BT_STATE_HIGH = 1
};

bool bt_uart_init(void);

enum BtLogicState bt_get_last_state(void);

#endif // BLUETOOTH_H

