#ifndef _RING_BUFFER_UI_H
#define _RING_BUFFER_UI_H

#include "ring_buffer_common.h"

uint8_t ring_buffer_init(ring_buffer_t *rbuf, uint8_t *buf, uint16_t len);
uint16_t ring_buffer_write(ring_buffer_t *rbuf, uint8_t *data, uint16_t data_len);
uint16_t ring_buffer_read(ring_buffer_t *rbuf, uint8_t *buf, uint16_t len);
uint16_t ring_buffer_remaining_space(ring_buffer_t *rbuf);

#endif //_RING_BUFFER_UI_H