#ifndef _ATT_DB_UI_H_
#define _ATT_DB_UI_H_

#include "att_db_common.h"

void att_db_attribute_group_type_add(att_db_info_t *info, uuid16_t group_type);
uint8_t att_db_attribute_is_group_handle(att_db_info_t *info, uuid16_t group_handle);
uint16_t att_db_attribute_add(att_db_info_t *info, uuid16_t type, uint8_t permissions, attribute_value_access_t *access);
uint8_t att_db_attribute_value_read(att_db_info_t *info, uint16_t att_handle, uint16_t offset, uint16_t len, uint8_t *value);
uint8_t att_db_attribute_value_write(att_db_info_t *info, uint16_t att_handle, uint16_t offset, uint16_t len, uint8_t *value);
uint8_t att_db_attribute_value_info_read(att_db_info_t *info, uint16_t att_handle, uint16_t *value_len, uint8_t **value_ptr);
uint8_t att_db_attribute_permissions_get(att_db_info_t *info, uint16_t att_handle);
uuid16_t att_db_attribute_type_get(att_db_info_t *info, uint16_t att_handle);
uint8_t att_db_attribute_group_end_get(att_db_info_t *info, uint16_t group_handle, uint16_t *group_end);
uint8_t att_db_attribute_find_by_group_type(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Group_Type, uint16_t *group_start, uint16_t *group_end);
uint8_t att_db_attribute_find_by_type(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Type, uint16_t *Attribute_Handle);
uint8_t att_db_attribute_find(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uint16_t *Attribute_Handle);

#endif  // _ATT_DB_UI_H_