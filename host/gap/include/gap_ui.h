#ifndef _GAP_UI_H
#define _GAP_UI_H

#include <stdint.h>
#include "gap_common.h"

void gap_init(void);
void gap_peripheral_alloc(uint8_t *peripheral_handle, gap_peripheral_context_t *context);
void gap_peripheral_init(uint8_t peripheral_handle);
void gap_events_handler_register(gap_events_handler_node_t *handler_node);
void gap_events_handler_unregister(gap_events_handler_node_t *handler_node);
void gap_msg_push(gap_msg_node_t *msg);

void gap_peripheral_advertising_data_builder_register(uint8_t peripheral_handle, gap_advertising_data_builder_node_t *builder_node);
void gap_peripheral_advertising_data_builder_unregister(uint8_t peripheral_handle, gap_advertising_data_builder_node_t *builder_node);
uint8_t gap_ad_structure_build(uint8_t *buffer, uint8_t ad_type, uint8_t *ad_data, uint8_t data_len);

#endif  // _GAP_UI_H