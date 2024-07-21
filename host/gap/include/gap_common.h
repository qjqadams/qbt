#ifndef _GAP_COMMON_H
#define _GAP_COMMON_H

#include "fsm_ui.h"
#include "hci_ui.h"
#include "gap_events.h"

#define GAP_DEVICE_NAME_MAX_SIZE  (16)

typedef enum {
    GAP_ROLE_PERIPHERAL,
} gap_role_type_t;

typedef void (*gap_events_handle_t)(gap_event_id_t event_id, void *param, void *original_param);

typedef struct gap_events_handler_node_s {
    struct node_s *next;
    void *original_param;
    gap_events_handle_t handle;
} gap_events_handler_node_t;

typedef uint8_t (*gap_advertising_data_build_t)(uint8_t *buffer, void *original_param);

typedef struct gap_advertising_data_builder_node_s {
    struct node_s *next;
    void *original_param;
    gap_advertising_data_build_t build;
} gap_advertising_data_builder_node_t;

typedef enum gap_address_generation_mode_e {
    GAP_ADDRESS_GENERATION_MODE_PUBLIC,
    GAP_ADDRESS_GENERATION_MODE_RANDOM,
    GAP_ADDRESS_GENERATION_MODE_RESOLVABLE_PRIVATE,
} gap_address_generation_mode_t;

// gap_peripheral_state_idle_context_t

typedef struct gap_peripheral_state_modes_entering_context_s {
    hci_cmd_code_t sending_code;
} gap_peripheral_state_modes_entering_context_t;

typedef struct gap_peripheral_state_modes_entered_context_s {
    uint8_t Connection_successfully_completed;
    // LE_Connection_Complete event param
    uint16_t Connection_Handle;
    uint8_t peer_device_address_type;
    uint8_t peer_device_address[6];
    uint8_t local_device_address_type;
    uint8_t local_device_address[6];
} gap_peripheral_state_modes_entered_context_t;

typedef struct gap_peripheral_state_modes_exiting_context_S {
    hci_cmd_code_t sending_code;
} gap_peripheral_state_modes_exiting_context_t;

// gap_peripheral_state_connected_context_t

typedef union gap_peripheral_state_context_u {
    gap_peripheral_state_modes_entering_context_t modes_entering;
    gap_peripheral_state_modes_entered_context_t modes_entered;
    gap_peripheral_state_modes_exiting_context_t modes_exiting;
} gap_peripheral_state_context_t;

typedef enum gap_peripheral_indication_e {
    GAP_PERIPHERAL_IND_MODES_ENTER,
    GAP_PERIPHERAL_IND_MODES_EXIT,
    GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW,
    GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED,
} gap_peripheral_indication_t;

typedef struct gap_peripheral_ind_modes_enter_param_s {
    uint8_t Device_Name[GAP_DEVICE_NAME_MAX_SIZE];
    uint8_t device_name_len;
    gap_address_generation_mode_t address_generation_mode;
    uint8_t random_address_to_use[6];
    gap_peripheral_modes_t peripheral_modes;
} gap_peripheral_ind_modes_enter_param_t;

// gap_peripheral_ind_modes_exit_param_t
// gap_peripheral_ind_hci_command_can_send_now_param_t

typedef struct gap_peripheral_ind_hci_event_packet_received_param_s {
    hci_event_packet_t *event_packet;
} gap_peripheral_ind_hci_event_packet_received_param_t;

typedef union gap_peripheral_ind_param_u {
    gap_peripheral_ind_modes_enter_param_t modes_enter;
    gap_peripheral_ind_hci_event_packet_received_param_t hci_event_packet_received;
} gap_peripheral_ind_param_t;

typedef union gap_peripheral_events_param_u {
    gap_evt_peripheral_modes_enter_finished_param_t modes_enter_finished;
    gap_evt_peripheral_modes_exit_finished_param_t modes_exit_finished;
    gap_evt_peripheral_modes_exited_param_t modes_exited;
    gap_evt_peripheral_disconnected_param_t disconnected;
    gap_evt_peripheral_connected_param_t connected;
} gap_peripheral_events_param_t;

typedef struct gap_peripheral_context_s {
    uint8_t Device_Name[GAP_DEVICE_NAME_MAX_SIZE];
    uint8_t device_name_len;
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
    fsm_t fsm;
    gap_peripheral_state_context_t state_context;
    gap_peripheral_events_param_t events_param;
    gap_peripheral_ind_param_t ind_param;
    hci_events_handler_node_t hci_events_handler_node;
    hci_can_send_notification_node_t hci_cmd_notification_node;
    node_t *advertising_data_builder_list;
    node_t *events_handler_list;
} gap_peripheral_context_t;

#endif  // _GAP_COMMON_H