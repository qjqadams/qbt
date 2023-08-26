#ifndef _L2CAP_COMMON_H
#define _L2CAP_COMMON_H

#include "list_ui.h"
#include "l2cap_packet.h"

typedef void (*l2cap_channel_handle_t)(uint16_t Connection_Handle, uint8_t *channel_data);

typedef struct l2cap_channel_handler_node_s {
    struct node_s *next;
    uint16_t Channel_ID;
    l2cap_channel_handle_t handle;
} l2cap_channel_handler_node_t;

typedef void (*l2cap_events_handle_t)(uint16_t event_id, void *param);

typedef struct l2cap_event_handler_node_s {
    struct node_s *next;
    l2cap_events_handle_t handle;
} l2cap_event_handler_node_t;

typedef void (*l2cap_can_send_notification_cb_t)(void *param);

typedef struct l2cap_can_send_notification_node_s {
    struct node_s *next;
    l2cap_can_send_notification_cb_t cb;
    void *param;
} l2cap_can_send_notification_node_t;

#endif  // _L2CAP_COMMON_H