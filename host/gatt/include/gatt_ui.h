#ifndef _GATT_UI_H
#define _GATT_UI_H

#include "gatt_common.h"
#include "assigned_numbers.h"

uint16_t gatt_permary_service_define(uuid16_t service_uuid);
uint16_t gatt_include_define(uint16_t service_handle, uint16_t end_group_handle, uuid16_t service_uuid);
uint16_t gatt_characteristic_definition(uint8_t properties, uuid16_t characteristic_uuid
    , attribute_value_access_t *characteristic_access, uint8_t characteristic_value_permissions
    , uint8_t descriptors_types, gatt_characteristic_descriptor_param_t *descriptors_param);
void gatt_init(void);

#endif  // _GATT_UI_H