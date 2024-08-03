#ifndef _L2CAP_INTERNAL_H_
#define _L2CAP_INTERNAL_H_

#include "l2cap_common.h"
#include "fsm_ui.h"

typedef enum l2cap_receive_state_e {
    L2CAP_RECEIVE_STATE_IDLE,
    L2CAP_RECEIVE_STATE_OPEN,
    L2CAP_RECEIVE_STATE_K_FRAME_RECEIVING,
    L2CAP_RECEIVE_STATE_B_FRAME_RECEIVING,
} l2cap_receive_state_t;

typedef struct l2cap_receive_state_b_frame_receiving_context_s {
    l2cap_channel_node_t *channel_node;
} l2cap_receive_state_b_frame_receiving_context_t;

typedef union l2cap_receive_state_context_u {
    l2cap_receive_state_b_frame_receiving_context_t b_frame_receiving;
} l2cap_receive_state_context_t;

typedef enum l2cap_receive_indication_e {
    L2CAP_RECEIVE_IND_HCI_EVT_OPENED,
    L2CAP_RECEIVE_IND_HCI_COMMAND_CAN_SEND_NOW,
    L2CAP_RECEIVE_IND_HCI_ACL_PACKET_RECEIVED,
} l2cap_receive_indication_t;

// typedef struct l2cap_receive_ind_hci_evt_opened_param_s {
//     uint16_t acl_max_len;
// } l2cap_receive_ind_hci_evt_opened_param_t;

typedef struct l2cap_receive_ind_hci_acl_can_send_now_param_s {
    l2cap_channel_node_t *channel_node;
} l2cap_receive_ind_hci_acl_can_send_now_param_t;

typedef struct l2cap_receive_ind_hci_acl_packet_received_param_s {
    hci_acl_packet_t *acl_packet;
} l2cap_receive_ind_hci_acl_packet_received_param_t;

typedef struct l2cap_receive_ind_param_s {
    // l2cap_receive_ind_hci_evt_opened_param_t hci_evt_opened;
    l2cap_receive_ind_hci_acl_can_send_now_param_t hci_command_can_send_now;
    l2cap_receive_ind_hci_acl_packet_received_param_t hci_acl_packet_received;
} l2cap_receive_ind_param_t;

typedef enum l2cap_send_state_e {
    L2CAP_SEND_STATE_IDLE,
    L2CAP_SEND_STATE_OPEN,
    L2CAP_SEND_STATE_K_FRAME_SENDING,
    L2CAP_SEND_STATE_B_FRAME_SENDING,
} l2cap_send_state_t;

typedef enum l2cap_send_indication_e {
    L2CAP_SEND_IND_HCI_EVT_OPENED,
    L2CAP_SEND_IND_SEND,
    L2CAP_SEND_IND_HCI_ACL_CAN_SEND_NOW,
    L2CAP_SEND_IND_HCI_ACL_PACKET_RECEIVED,
} l2cap_send_indication_t;

// typedef struct l2cap_send_ind_hci_evt_opened_param_s {
//     uint16_t acl_max_len;
// } l2cap_send_ind_hci_evt_opened_param_t;

typedef struct l2cap_send_ind_send_param_s {
    l2cap_channel_node_t *channel_node;
} l2cap_send_ind_send_param_t;

typedef struct l2cap_send_ind_hci_acl_can_send_now_param_s {
    l2cap_channel_node_t *channel_node;
} l2cap_send_ind_hci_acl_can_send_now_param_t;

typedef struct l2cap_send_ind_hci_acl_packet_received_param_s {
    hci_acl_packet_t *acl_packet;
} l2cap_send_ind_hci_acl_packet_received_param_t;


typedef struct l2cap_send_ind_param_s {
    // l2cap_send_ind_hci_evt_opened_param_t hci_evt_opened;
    l2cap_send_ind_hci_acl_can_send_now_param_t hci_acl_can_send_now;
    l2cap_send_ind_hci_acl_packet_received_param_t hci_acl_packet_received;
    l2cap_send_ind_send_param_t send;
} l2cap_send_ind_param_t;

typedef struct l2cap_context_s {
    uint16_t acl_max_len;
    hci_events_handler_node_t hci_events_handler_node;
    node_t *channel_list;
    node_t *events_handler_list;
    fsm_t receive_fsm;
    l2cap_receive_state_context_t receive_state_context;
    l2cap_receive_ind_param_t receive_ind_param;
    fsm_t send_fsm;
    l2cap_send_ind_param_t send_ind_param;
    hci_can_send_notification_node_t hci_acl_notification_node;
} l2cap_context_t;
extern l2cap_context_t l2cap_context;


#endif  // _L2CAP_INTERNAL_H_