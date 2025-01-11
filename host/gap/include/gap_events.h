#ifndef _GAP_EVT_H
#define _GAP_EVT_H

#include "gap_modes.h"

typedef enum gap_evt_id_u {
    GAP_EVT_OPENED,
    GAP_EVT_PERIPHERAL_DISCONNECTED,
    GAP_EVT_PERIPHERAL_CONNECTED,
} gap_evt_id_t;

typedef struct gap_evt_param_u gap_evt_param_t;

typedef void (*gap_evt_handle_t)(gap_evt_id_t evt_id, gap_evt_param_t *evt_param, void *original_param);

typedef struct gap_evt_handler_node_s {
    struct node_s *next;
    void *original_param;
    gap_evt_handle_t handle;
} gap_evt_handler_node_t;

// GAP_EVT_OPENED
// No parameter

// GAP_EVT_PERIPHERAL_MODES_EXITED
typedef struct gap_evt_peripheral_modes_exited_param_s {
    gap_handle_t peripheral_handle;
} gap_evt_peripheral_modes_exited_param_t;

// GAP_EVT_PERIPHERAL_DISCONNECTED
typedef struct gap_evt_peripheral_disconnected_param_s {
    gap_handle_t peripheral_handle;
} gap_evt_peripheral_disconnected_param_t;

// GAP_EVT_PERIPHERAL_CONNECTED
typedef struct gap_evt_peripheral_connected_param_s {
    gap_handle_t peripheral_handle;
    uint16_t Connection_Handle;
    uint8_t peer_device_address_type;
    uint8_t peer_device_address[6];
    uint8_t local_device_address_type;
    uint8_t local_device_address[6];
} gap_evt_peripheral_connected_param_t;

typedef struct gap_evt_param_u {
    gap_evt_peripheral_modes_exited_param_t peripheral_modes_exited;
    gap_evt_peripheral_disconnected_param_t peripheral_disconnected;
    gap_evt_peripheral_connected_param_t peripheral_connected;
} gap_evt_param_t;

#endif  // _GAP_EVT_H