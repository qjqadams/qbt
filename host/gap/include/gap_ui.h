#ifndef _GAP_UI_H
#define _GAP_UI_H

#include <stdint.h>
#include "gap_common.h"

void gap_peripheral_events_handler_register(uint8_t peripheral_handle, gap_peripheral_events_handler_node_t *handler_node);
void gap_peripheral_events_handler_unregister(uint8_t peripheral_handle, gap_peripheral_events_handler_node_t *handler_node);
uint8_t gap_peripheral_create(uint8_t *peripheral_handle, gap_peripheral_context_t *context/*, gatt_server_context_t *gatt_server_context*/);
void gap_peripheral_destory(uint8_t peripheral_handle);
void gap_peripheral_modes_enter(uint8_t peripheral_handle, gap_peripheral_modes_t *peripheral_modes, uint8_t Own_Address_Type, uint8_t *Random_Address, uint8_t *Device_Name);
void gap_peripheral_modes_exit(uint8_t peripheral_handle);
void gap_peripheral_advertising_data_builder_register(uint8_t peripheral_handle, gap_advertising_data_builder_node_t *builder_node);
void gap_peripheral_advertising_data_builder_unregister(uint8_t peripheral_handle, gap_advertising_data_builder_node_t *builder_node);
uint8_t gap_ad_structure_build(uint8_t *buffer, uint8_t ad_type, uint8_t *ad_data, uint8_t data_len);
void gap_events_handler_register(gap_events_handler_node_t *handler_node);
void gap_events_handler_unregister(gap_events_handler_node_t *handler_node);
void gap_init(void);

#endif  // _GAP_UI_H