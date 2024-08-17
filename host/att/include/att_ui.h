#ifndef _ATT_UI_H
#define _ATT_UI_H

#include "att_common.h"

void att_can_send_notification_add(att_can_send_notification_node_t *notification_node);
void att_alloc(uint8_t *att_handle, att_context_t *context);
void att_init(uint8_t att_handle, uint8_t gap_handle, gap_role_type_t gap_role);

#endif  // _ATT_UI_H