#ifndef _RING_BUFFER_UI_H
#define _RING_BUFFER_UI_H

#include "ring_buffer_common.h"

int ring_buffer_init(ring_buffer_t *rbuf, void *buf, unsigned short len);
unsigned short ring_buffer_write(ring_buffer_t *rbuf, void *data, unsigned short data_len);
unsigned short ring_buffer_read(ring_buffer_t *rbuf, void *buf, unsigned short len);
unsigned short ring_buffer_remaining_space(ring_buffer_t *rbuf);

#endif //_RING_BUFFER_UI_H