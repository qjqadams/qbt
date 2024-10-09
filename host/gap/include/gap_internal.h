#ifndef _GAP_INTERNAL_H_
#define _GAP_INTERNAL_H_

#include "fsm_ui.h"
#include "port_ui.h"
#include "hci_ui.h"
#include "gap_common.h"

#define GAP_PERIPHERAL_MAX_NUM  (4)

typedef enum gap_peripheral_state_s {
    GAP_PERIPHERAL_STATE_IDLE,
    GAP_PERIPHERAL_STATE_MODES_ENTERING,
    GAP_PERIPHERAL_STATE_MODES_ENTERED,
    GAP_PERIPHERAL_STATE_MODES_EXITING,
    GAP_PERIPHERAL_STATE_CONNECTED,
} gap_peripheral_state_t;

typedef enum gap_state_s {
    GAP_STATE_IDLE,
    GAP_STATE_INITIALIZING,
    GAP_STATE_OPENED,
    // GAP_STATE_PERIPHERAL_ONGOING,
} gap_state_t;

// gap_state_idle_context_t

typedef struct gap_state_initializing_context_s {
    hci_cmd_code_t sending_code;
} gap_state_initializing_context_t;

// gap_state_open_context_t
// gap_state_peripheral_ongoing_context_t

typedef union gap_state_context_u {
    gap_state_initializing_context_t initializing;
} gap_state_context_t;

typedef enum gap_indication_e {
    GAP_IND_HCI_EVT_OPENED,
    GAP_IND_HCI_COMMAND_CAN_SEND_NOW,
    GAP_IND_HCI_EVENT_PACKET_RECEIVED,
} gap_indication_t;

// gap_ind_hci_evt_opened_param_t

// gap_ind_hci_command_can_send_now_param_t

typedef struct gap_ind_hci_event_packet_received_param_s {
    hci_event_packet_t *event_packet;
} gap_ind_hci_event_packet_received_param_t;

typedef struct gap_ind_param_u {
    gap_ind_hci_event_packet_received_param_t hci_event_packet_received;
} gap_ind_param_t;

typedef struct gap_context_s {
    uint8_t public_device_address[6];
    gap_peripheral_context_t *peripheral_context[GAP_PERIPHERAL_MAX_NUM];
    hci_events_handler_node_t hci_events_handler_node;
    hci_can_send_notification_node_t hci_cmd_notification_node;
    node_t *msg_list;
    gap_msg_node_t *msg_in_process;
    gap_msg_result_t msg_result;
    node_t *events_handler_list;
    fsm_t fsm;
    gap_state_context_t state_context;
    // gap_indication_t indication;
    gap_ind_param_t ind_param;
} gap_context_t;

extern gap_context_t gap_context;

extern void gap_call_events_handler(gap_event_id_t event_id, void *param);
extern void gap_try_to_process_next_msg(gap_context_t *context);
extern void gap_msg_process_finished(void **params);

extern gap_peripheral_context_t *gap_peripheral_context_get(uint8_t peripheral_handle);

#endif  // _GAP_INTERNAL_H_