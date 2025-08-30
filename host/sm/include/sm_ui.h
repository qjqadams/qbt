#ifndef _SM_UI_H
#define _SM_UI_H

#include "sm_common.h"

void sm_init(void);
void sm_connection_resource_add(sm_connection_resource_t *resource, gap_handle_t gap_handle);
void sm_evt_handler_register(sm_evt_handler_node_t *handler_node);
// void sm_req(sm_req_t *req);

#endif  // _SM_UI_H