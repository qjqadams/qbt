#ifndef _GAP_EVENTS_H
#define _GAP_EVENTS_H

#include "gap_modes.h"

typedef enum gap_event_id_u {
    GAP_EVT_OPENED,
    GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED,
    GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED,
    GAP_EVT_PERIPHERAL_CONNECTED,
} gap_event_id_t;

// GAP_EVT_OPENED
// No parameter

// GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED
typedef struct gap_evt_peripheral_modes_enter_finished_param_s {
    uint8_t Advertising_Handle;
} gap_evt_peripheral_modes_enter_finished_param_t;

// GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED
typedef struct gap_evt_peripheral_modes_exit_finished_param_s {
    uint8_t Advertising_Handle;
} gap_evt_peripheral_modes_exit_finished_param_t;

// GAP_EVT_PERIPHERAL_CONNECTED
typedef struct gap_evt_peripheral_connected_param_s {
    uint16_t Connection_Handle;
    uint8_t Advertising_Handle;
    uint8_t peer_device_address_type;
    uint8_t peer_device_address[6];
    uint8_t local_device_address_type;
    uint8_t local_device_address[6];
} gap_evt_peripheral_connected_param_t;

#endif  // _GAP_EVENTS_H