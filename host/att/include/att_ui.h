#ifndef _ATT_UI_H
#define _ATT_UI_H

#include "att_common.h"

void att_attribute_group_type_add(uuid16_t group_type);
uint16_t att_attribute_add(uuid16_t type, uint8_t permissions, uint16_t value_len, uint8_t *value, uint16_t max_variable_len, att_attribute_updated_cb_t updated_cb, void *cb_param);
// uint8_t att_attribute_value_info_get(uint16_t Attribute_Handle, uint16_t *value_len, uint8_t **value_ptr);
void att_attribute_value_updated_by_local(uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len);
// void att_attribute_value_written(uint16_t Attribute_Handle)

void att_connection_resource_add(att_connection_resource_t *resource, gap_handle_t gap_handle);
void att_req(att_req_t *req);
void att_evt_handler_register(att_evt_handler_node_t *handler_node);
void att_evt_handler_unregister(att_evt_handler_node_t *handler_node);
void att_init(void);

#endif  // _ATT_UI_H