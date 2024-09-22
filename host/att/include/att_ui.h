#ifndef _ATT_UI_H
#define _ATT_UI_H

#include "att_common.h"

void att_db_attribute_group_type_add(uint8_t att_context_handle, uuid16_t group_type);
uint16_t att_db_attribute_add(uint8_t att_context_handle, uuid16_t type, uint8_t permissions, uint16_t value_len, uint8_t *value, uint16_t max_variable_len, att_attribute_written_cb_t written_cb, void *cb_param);
uint8_t att_db_attribute_value_info_get(uint8_t att_context_handle, uint16_t Attribute_Handle, uint16_t *value_len, uint8_t **value_ptr);
void att_db_attribute_value_update(uint8_t att_context_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len);
// void att_db_attribute_value_written(uint8_t att_context_handle, uint16_t Attribute_Handle)

void att_alloc(uint8_t *att_context_handle, att_context_t *context);
void att_init(uint8_t att_context_handle, uint8_t gap_handle, gap_role_type_t gap_role);
void att_msg_push(uint8_t att_context_handle, att_msg_node_t *msg);

#endif  // _ATT_UI_H