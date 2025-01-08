#ifndef _LTV_UI_H_
#define _LTV_UI_H_

#include "ltv_common.h"

uint8_t ltv_complete_local_name_build(uint8_t *in, uint8_t *name, uint8_t name_len);
uint8_t ltv_flags_build(uint8_t *in, uint8_t Flags);
uint8_t *ltv_find(uint8_t *in, uint8_t len, uint8_t data_type);

#endif  // _LTV_UI_H_