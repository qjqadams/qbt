#ifndef _GAP_COMMON_H
#define _GAP_COMMON_H

#include "hci_ui.h"
#include "gap_req.h"
#include "gap_events.h"
#include "ltv_ui.h"

// =====================================================
// peripheral相关
// =====================================================
typedef enum gap_peripheral_state_s {
    GAP_PERIPHERAL_STATE_UNINIT,
    GAP_PERIPHERAL_STATE_IDLE,
    GAP_PERIPHERAL_STATE_MODES_ENTERING,
    GAP_PERIPHERAL_STATE_MODES_ENTERED,
    GAP_PERIPHERAL_STATE_MODES_EXITING,
    GAP_PERIPHERAL_STATE_CONNECTED,
} gap_peripheral_state_t;

typedef struct gap_peripheral_context_s {
    struct node_s *next;
    hci_connection_resource_t hci_connection_resource;
    gap_peripheral_state_t state;
    uint8_t Device_Name[GAP_DEVICE_NAME_MAX_SIZE];
    gap_address_generation_mode_t address_generation_mode;
    uint8_t random_address_to_use[6];
    uint8_t local_device_address_type;
    uint8_t local_device_address[6];
    uint8_t Advertising_Handle;
    gap_peripheral_modes_t modes;
    // TODO: Which address type should be used, Static address, Private address or Public Private address?
    uint16_t Connection_Handle;
    uint8_t peer_device_address_type;
    uint8_t peer_device_address[6];
} gap_peripheral_context_t;

#endif  // _GAP_COMMON_H