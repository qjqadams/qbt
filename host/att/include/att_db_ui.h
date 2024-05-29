#ifndef _ATT_DB_UI_H
#define _ATT_DB_UI_H

#include "att_common.h"

void att_db_attribute_group_type_add(uuid16_t group_type);
uint8_t att_db_attribute_is_group_handle(uuid16_t group_handle);
uint16_t att_db_attribute_add(uuid16_t type, uint8_t permissions, attribute_value_access_t *access);
uint8_t att_db_attribute_value_read(uint16_t att_handle, uint16_t offset, uint16_t len, uint8_t *value);
uint8_t att_db_attribute_value_write(uint16_t att_handle, uint16_t offset, uint16_t len, uint8_t *value);
uint8_t att_db_attribute_value_info_read(uint16_t att_handle, uint16_t *value_len, uint8_t **value_ptr);
uint8_t att_db_attribute_permissions_get(uint16_t att_handle);
uuid16_t att_db_attribute_type_get(uint16_t att_handle);
uint8_t att_db_attribute_group_end_get(uint16_t group_handle, uint16_t *group_end);
uint8_t att_db_attribute_find_by_group_type(uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Group_Type, uint16_t *group_start, uint16_t *group_end);
uint8_t att_db_attribute_find_by_type(uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Type, uint16_t *Attribute_Handle);
uint8_t att_db_attribute_find(uint16_t Starting_Handle, uint16_t Ending_Handle, uint16_t *Attribute_Handle);

#endif  // _ATT_DB_UI_H