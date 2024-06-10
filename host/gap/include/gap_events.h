#ifndef _GAP_EVENTS_H
#define _GAP_EVENTS_H

#include "gap_modes.h"

typedef enum gap_event_id_u {
    GAP_EVT_OPENED,
    GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED,
    GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED,
    GAP_EVT_PERIPHERAL_CONNECTED,
    GAP_EVT_PERIPHERAL_SET_ADVERTISING_DATA,
} gap_event_id_t;

// GAP_EVT_OPENED
// No parameter

typedef enum gap_peripheral_event_id_u {
    GAP_PERIPHERAL_EVT_MODES_ENTER_FINISHED,
    GAP_PERIPHERAL_EVT_MODES_EXIT_FINISHED,
    GAP_PERIPHERAL_EVT_MODES_EXITED,
    GAP_PERIPHERAL_EVT_DISCONNECTED,
    GAP_PERIPHERAL_EVT_CONNECTED,
} gap_peripheral_event_id_t;

// GAP_PERIPHERAL_EVT_MODES_ENTER_FINISHED
typedef struct gap_peripheral_evt_modes_enter_finished_param_s {
    uint8_t peripheral_handle;
} gap_peripheral_evt_modes_enter_finished_param_t;

// GAP_PERIPHERAL_EVT_MODES_EXIT_FINISHED
typedef struct gap_peripheral_evt_modes_exit_finished_param_s {
    uint8_t peripheral_handle;
} gap_peripheral_evt_modes_exit_finished_param_t;

// GAP_PERIPHERAL_EVT_MODES_EXITED
typedef struct gap_peripheral_evt_modes_exited_param_s {
    uint8_t peripheral_handle;
} gap_peripheral_evt_modes_exited_param_t;

// GAP_PERIPHERAL_EVT_DISCONNECTED
typedef struct gap_peripheral_evt_disconnected_param_s {
    uint8_t peripheral_handle;
} gap_peripheral_evt_disconnected_param_t;

// GAP_EVT_PERIPHERAL_CONNECTED
typedef struct gap_peripheral_evt_connected_param_s {
    uint8_t peripheral_handle;
    uint16_t Connection_Handle;
    uint8_t peer_device_address_type;
    uint8_t peer_device_address[6];
    uint8_t local_device_address_type;
    uint8_t local_device_address[6];
} gap_peripheral_evt_connected_param_t;

#endif  // _GAP_EVENTS_H