#ifndef _GAP_UI_H
#define _GAP_UI_H

#include <stdint.h>
#include "gap_common.h"

void gap_init(void);
uint8_t gap_events_handler_register(gap_events_handler_node_t *handler_node);
uint8_t gap_events_handler_unregister(gap_events_handler_node_t *handler_node);
uint8_t gap_role_create(gap_role_t role, uint8_t *gap_role_handle);
void gap_peripheral_modes_enter(uint8_t gap_role_handle, gap_peripheral_modes_t *peripheral_modes, uint8_t *Device_Name, uint8_t Own_Address_Type, uint8_t *Random_Address);
void gap_peripheral_modes_exit(uint8_t gap_role_handle);

#endif  // _GAP_UI_H