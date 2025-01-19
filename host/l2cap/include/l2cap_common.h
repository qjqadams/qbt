#ifndef _L2CAP_COMMON_H
#define _L2CAP_COMMON_H

#include "list_ui.h"
#include "assigned_numbers.h"
#include "l2cap_packet.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "l2cap_req.h"

#define L2CAP_RECEIVE_BUFFER_SIZE  (672)

// l2cap cid
#define L2CAP_CID_NULL_IDENTIFIER  (0x0000)
// Channel_ID name space on ACL-U logical links
#define L2CAP_CID_ACL_SIGNALING_CHANNEL  (0x0001)
#define L2CAP_CID_ACL_CONNECTIONLESS_CHANNEL  (0x0002)
#define L2CAP_CID_ACL_PREVIOUSLY  (0x0003)
#define L2CAP_CID_ACL_BR_EDR_Security_Manager  (0x0007)
#define L2CAP_CID_ACL_DYNAMICALLY_ALLOCATED_START  (0x0040)
#define L2CAP_CID_ACL_DYNAMICALLY_ALLOCATED_END  (0xFFFF)
// Channel_ID name space on LE-U logical links
#define L2CAP_CID_LE_ATTRIBUTE_PROTOCOL  (0x0004)
#define L2CAP_CID_LE_SIGNALING_CHANNEL  (0x0005)
#define L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL  (0x0006)
#define L2CAP_CID_LE_ASSIGNED_NUMBERS_START  (0x0020)
#define L2CAP_CID_LE_ASSIGNED_NUMBERS_END  (0x003E)
#define L2CAP_CID_LE_DYNAMICALLY_ALLOCATED_START (0x0040)
#define L2CAP_CID_LE_DYNAMICALLY_ALLOCATED_END (0x007F)

typedef enum l2cap_channel_state_s {
    L2CAP_CHANNEL_STATE_DISCONNECTED,
    L2CAP_CHANNEL_STATE_CONNECTED,
    L2CAP_CHANNEL_STATE_CONFIGURING,
    L2CAP_CHANNEL_STATE_OPENED,
} l2cap_channel_state_t;

typedef enum l2cap_modes_s {
    L2CAP_MODE_BASIC_L2CAP,
    L2CAP_MODE_FLOW_CONTROL,
    L2CAP_MODE_RETRANSMISSION,
    L2CAP_MODE_ENHANCED_RETRANSMISSION,
    L2CAP_MODE_STREAMING,
    L2CAP_MODE_LE_CREDIT_BASED_FLOW_CONTROL,
    L2CAP_MODE_ENHANCED_CREDIT_BASED_FLOW_CONTROL,
} l2cap_channel_modes_t;

typedef void (*l2cap_received_cb_t)(void *original_param, uint8_t *data, uint16_t data_len);
typedef void (*l2cap_connected_cb_t)(void *original_param, uint16_t send_mtu, uint16_t receive_mtu);

typedef struct l2cap_channel_node_s {
    struct node_s *next;
    gap_handle_t gap_handle;
    uint16_t PSM;
    uint16_t Local_Channel_ID;
    uint16_t Send_MTU;
    uint16_t Send_MPS;  // LE Credit Based Flow Control Mode (LE only) or Enhanced Credit Based Flow Control Mode (BR/EDR and LE)
    l2cap_channel_modes_t mode;
    l2cap_channel_state_t state;
    uint16_t Connection_Handle;
    uint16_t Peer_Channel_ID;
    uint16_t Receive_MTU;
    uint16_t Receive_MPS;
    // send
    uint16_t receive_Credits;
    uint16_t receive_len;
    uint16_t wait_receive_len;
    uint8_t *received_data;
    // receive
    uint8_t send_Credits;
    uint16_t send_len;
    uint16_t wait_send_len;
    uint8_t *send_data;
    void *connected_param;
    l2cap_connected_cb_t connected_cb;
    void *received_param;
    l2cap_received_cb_t received_cb;
} l2cap_channel_node_t;

#endif  // _L2CAP_COMMON_H