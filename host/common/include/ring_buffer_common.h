#ifndef _RING_BUFFER_COMMON_H
#define _RING_BUFFER_COMMON_H

#include <stdint.h>

typedef struct ring_buffer_s {
    uint8_t *buf;
    uint16_t len;
    uint16_t read_index;
    uint16_t write_index;
} ring_buffer_t;

#endif //_RING_BUFFER_COMMON_H