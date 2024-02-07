#ifndef _L2CAP_UI_H
#define _L2CAP_UI_H

#include "l2cap_common.h"

uint8_t l2cap_events_handler_register(l2cap_events_handler_node_t *node);
uint8_t l2cap_events_handler_unregister(l2cap_events_handler_node_t *handler_node);
uint8_t l2cap_channel_register(l2cap_channel_node_t *node);
uint8_t l2cap_channel_unregister(l2cap_channel_node_t *node);
uint8_t *l2cap_send_buffer_get(uint16_t Connection_Handle, uint16_t Local_Channel_ID);
void l2cap_packet_send(uint16_t Connection_Handle, uint16_t Channel_ID, uint8_t *data, uint16_t data_len);
void l2cap_can_send_notification_add(l2cap_can_send_notification_node_t *notification_node);
void l2cap_init(void);

#endif  // _L2CAP_UI_H