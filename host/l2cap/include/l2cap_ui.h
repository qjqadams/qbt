#ifndef _L2CAP_UI_H
#define _L2CAP_UI_H

#include "l2cap_common.h"

uint8_t l2cap_events_handler_register(l2cap_events_handler_node_t *node);
uint8_t l2cap_events_handler_unregister(l2cap_events_handler_node_t *handler_node);
uint8_t l2cap_channel_register(l2cap_channel_node_t *node);
uint8_t l2cap_channel_unregister(l2cap_channel_node_t *node);
void l2cap_packet_send(l2cap_channel_node_t *channel_node, uint8_t *Information_Payload, uint16_t PDU_Length);
void l2cap_init(void);

#endif  // _L2CAP_UI_H