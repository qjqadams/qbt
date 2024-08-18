#ifndef _ATT_INTERNAL_H_
#define _ATT_INTERNAL_H_

#include "att_common.h"

#define ATT_MAX_NUM  (4)

extern att_context_t *att_contexts[ATT_MAX_NUM];

extern att_context_t *att_context_get(uint8_t att_handle);

extern uint8_t att_db_attribute_is_group_handle(att_db_info_t *info, uuid16_t group_handle);
extern uint8_t att_db_attribute_value_info_get(att_db_info_t *info, uint16_t att_handle, uint16_t *value_len, uint8_t **value_ptr);
void att_db_attribute_value_changed(att_db_info_t *info, uint16_t att_handle);
extern uint8_t att_db_attribute_permissions_get(att_db_info_t *info, uint16_t att_handle);
extern uuid16_t att_db_attribute_type_get(att_db_info_t *info, uint16_t att_handle);
extern uint8_t att_db_attribute_group_end_get(att_db_info_t *info, uint16_t group_handle, uint16_t *group_end);
extern uint8_t att_db_attribute_find_by_group_type(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Group_Type, uint16_t *group_start, uint16_t *group_end);
extern uint8_t att_db_attribute_find_by_type(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Type, uint16_t *Attribute_Handle);
extern uint8_t att_db_attribute_find(att_db_info_t *info, uint16_t Starting_Handle, uint16_t Ending_Handle, uint16_t *Attribute_Handle);

#endif  // _ATT_INTERNAL_H_