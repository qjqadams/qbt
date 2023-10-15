#ifndef _ATT_UI_H
#define _ATT_UI_H

#include "att_common.h"

uint16_t att_attribute_add(uuid16_t type, uint8_t permissions, att_access_mode_t access_mode, attribute_value_access_t *access);
uint16_t att_attribute_value_read(uint16_t handle, uint16_t offset, uint16_t len, uint8_t *value);
uint16_t att_attribute_value_write(uint16_t handle, uint16_t offset, uint16_t len, uint8_t *value);
void att_init(void);

#endif  // _ATT_UI_H