#ifndef _GAP_UI_H
#define _GAP_UI_H

#include <stdint.h>
#include "gap_common.h"

gap_handle_t gap_peripheral_add(gap_peripheral_context_t *context);
void gap_peripheral_init(gap_handle_t handle);
void gap_req(gap_req_node_t *req);

void gap_evt_handler_register(gap_evt_handler_node_t *handler_node);
void gap_evt_handler_unregister(gap_evt_handler_node_t *handler_node);
void gap_init(void);

#endif  // _GAP_UI_H