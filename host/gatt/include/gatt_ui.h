#ifndef _GATT_UI_H
#define _GATT_UI_H

#include "gatt_common.h"
#include "assigned_numbers.h"

uint16_t gatt_permary_service_define(uint8_t gatt_server_handle, gatt_service_definition_value_t *definition_value);
uint16_t gatt_include_define(uint8_t gatt_server_handle, gatt_include_definition_value_t *definition_value);
uint16_t gatt_characteristic_definition(uint8_t gatt_server_handle, gatt_characteristic_declaration_value_t *declaration_value, uint8_t *characteristic_value, uint16_t characteristic_value_len
    , uint8_t characteristic_value_permissions, gatt_server_characteristic_value_written_cb_t written_cb, void *cb_param, uint8_t descriptors_types, gatt_characteristic_descriptor_param_t *descriptors_param);
void gatt_server_alloc(uint8_t *gatt_server_handle, gatt_server_context_t *context);
void gatt_server_init(uint8_t gatt_server_handle, uint8_t att_context_handle);
void gatt_server_characteristic_update(uint8_t gatt_server_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len);
void gatt_init(void);

#endif  // _GATT_UI_H