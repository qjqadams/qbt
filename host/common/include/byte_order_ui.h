#ifndef _BYTE_ORDER_UI_H
#define _BYTE_ORDER_UI_H

#include <stdint.h>

#define UIN16_BYTE_ORDER_CONVERT(val)  (uint16_t)(((val & 0x00FF) << 8) | ((val & 0xFF00) >> 8))

#define UIN32_BYTE_ORDER_CONVERT(val)  (uint32_t)(((val & 0x000000FF) << 24) | ((val & 0x0000FF00) << 8) \
    | ((val & 0x00FF0000) >> 8) | ((val & 0xFF000000) >> 24))

#define UIN64_BYTE_ORDER_CONVERT(val)  (uint64_t)(((val & 0x00000000000000FF) << 56) | ((val & 0x000000000000FF00) << 40) \
    | ((val & 0x0000000000FF0000) << 24) | ((val & 0x00000000FF000000) << 8) | ((val & 0x000000FF00000000) >> 8) \
    | ((val & 0x0000FF0000000000) >> 24) | ((val & 0x00FF000000000000) >> 40) | ((val & 0xFF00000000000000) >> 56))

void byte_order_convert(uint8_t *dest, uint8_t *src, uint16_t size);

#endif  // _BYTE_ORDER_UI_H