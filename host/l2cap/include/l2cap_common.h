#ifndef _L2CAP_COMMON_H
#define _L2CAP_COMMON_H

#include "list_ui.h"
#include "l2cap_packet.h"

#define L2CAP_CHANNEL_TRANSPORT_BUFFER_SIZE (256)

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

typedef void (*l2cap_channel_handle_t)(uint16_t Connection_Handle, uint16_t Channel_ID, uint8_t *channel_data, uint16_t data_len);

typedef struct l2cap_channel_node_s {
    struct node_s *next;
    uint16_t Connection_Handle;
    uint16_t Channel_ID;
    l2cap_channel_handle_t handle;
    uint16_t receive_len;
    uint16_t wait_receive_len;
    uint8_t receive_data[L2CAP_CHANNEL_TRANSPORT_BUFFER_SIZE];
} l2cap_channel_node_t;

typedef void (*l2cap_events_handle_t)(uint16_t event_id, void *param);

typedef struct l2cap_events_handler_node_s {
    struct node_s *next;
    l2cap_events_handle_t handle;
} l2cap_events_handler_node_t;

typedef void (*l2cap_can_send_notification_cb_t)(void *param);
typedef uint8_t (*l2cap_channel_can_send_t)(void *param);

typedef struct l2cap_can_send_notification_node_s {
    struct node_s *next;
    l2cap_channel_can_send_t can_send;
    void *can_send_param;
    l2cap_can_send_notification_cb_t cb;
    void *cb_param;
} l2cap_can_send_notification_node_t;

#endif  // _L2CAP_COMMON_H