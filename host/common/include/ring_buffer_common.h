#ifndef _RING_BUFFER_COMMON_H
#define _RING_BUFFER_COMMON_H

typedef struct ring_buffer_s {
    unsigned char *buf;
    unsigned short len;
    unsigned short read_index;
    unsigned short write_index;
} ring_buffer_t;

#endif //_RING_BUFFER_COMMON_H