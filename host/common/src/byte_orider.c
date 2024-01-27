#include <stdint.h>

void byte_order_convert(uint8_t *dest, uint8_t *src, uint16_t size)
{
    uint16_t i = 0;

    for(; i < size; i++) {
        dest[i] = src[size - i - 1];
    }
}