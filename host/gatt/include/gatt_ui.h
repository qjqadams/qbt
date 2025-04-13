#ifndef _GATT_UI_H
#define _GATT_UI_H

#include "gatt_common.h"
#include "assigned_numbers.h"

uint16_t gatt_primary_service_define(gatt_service_definition_value_t *definition_value);
uint16_t gatt_include_define(gatt_include_definition_value_t *definition_value);
uint16_t gatt_characteristic_definition(gatt_characteristic_declaration_value_t *declaration_value, uint8_t *characteristic_value, uint16_t characteristic_value_len
    , uint8_t characteristic_value_permissions, gatt_characteristic_value_updated_cb_t written_cb, void *cb_param, uint8_t descriptors_types, gatt_characteristic_descriptor_param_t *descriptors_param);
void gatt_connection_resource_add(gatt_connection_resource_t *resource, gap_handle_t gap_handle);
void gatt_req(gatt_req_t *req);
void gatt_evt_handler_register(gatt_evt_handler_node_t *handler_node);
void gatt_evt_handler_unregister(gatt_evt_handler_node_t *handler_node);
void gatt_init(void);

#endif  // _GATT_UI_H