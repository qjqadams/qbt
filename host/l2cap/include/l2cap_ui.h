#ifndef _L2CAP_UI_H
#define _L2CAP_UI_H

#include "l2cap_common.h"

l2cap_channel_handle_t l2cap_channel_add(l2cap_channel_node_t *node);
void l2cap_req(l2cap_req_node_t *node);
void l2cap_init(void);

#endif  // _L2CAP_UI_H