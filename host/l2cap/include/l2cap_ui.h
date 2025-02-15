#ifndef _L2CAP_UI_H
#define _L2CAP_UI_H

#include "l2cap_common.h"

l2cap_channel_handle_t l2cap_channel_add(l2cap_channel_node_t *node, gap_handle_t gap_handle, uint16_t PSM, uint16_t Send_MTU, void *connected_param, l2cap_connected_cb_t connected_cb, void *received_param, l2cap_received_cb_t received_cb);
l2cap_channel_handle_t l2cap_fixed_channel_add(l2cap_channel_node_t *node, gap_handle_t gap_handle, uint16_t CID, uint16_t Send_MTU, void *connected_param, l2cap_connected_cb_t connected_cb, void *received_param, l2cap_received_cb_t received_cb);
void l2cap_req(l2cap_req_node_t *node);
void l2cap_init(void);

#endif  // _L2CAP_UI_H