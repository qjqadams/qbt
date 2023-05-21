#include <string.h>
#include "ring_buffer_common.h"

#define MIN(a,b) (((a) < (b)) ? (a) : (b))
#define IS_POWER_OF_2(n) (n != 0 && ((n & (n - 1)) == 0))

int ring_buffer_init(ring_buffer_t *rbuf, void *buf, unsigned short len)
{
	if(!IS_POWER_OF_2(len))
		return -1;
    rbuf->buf = buf;
    rbuf->len = len;
    rbuf->read_index = 0;
    rbuf->write_index = 0;
    return 0;
}

unsigned short ring_buffer_write(ring_buffer_t *rbuf, void *data, unsigned short len)
{
    unsigned short l;

    len = MIN(len, rbuf->len - rbuf->write_index + rbuf->read_index);

    /* first put the data starting from write_index to data end */
    l = MIN(len, rbuf->len - (rbuf->write_index & (rbuf->len - 1)));
    memcpy((unsigned char *)(rbuf->buf) + (rbuf->write_index & (rbuf->len - 1)), data, l);

    /* then put the rest (if any) at the beginning of the data */
    memcpy(rbuf->buf, data + l, len - l);

    rbuf->write_index += len;
    return len;
}

unsigned short ring_buffer_read(ring_buffer_t *rbuf, void *buf, unsigned short len)
{
    unsigned short l;

    len = MIN(len, rbuf->write_index - rbuf->read_index);

    /* first get the data from rbuf->read_index until the end of the buffer */
    l = MIN(len, rbuf->len - (rbuf->read_index & (rbuf->len - 1)));
    memcpy(buf, (unsigned char *)(rbuf->buf) + (rbuf->read_index & (rbuf->len - 1)), l);

    /* then get the rest (if any) from the beginning of the buffer */
    memcpy(buf + l, rbuf->buf, len - l);

    rbuf->read_index += len;
    return len;
}

unsigned short ring_buffer_remaining_space(ring_buffer_t *rbuf)
{
    return rbuf->len - rbuf->write_index + rbuf->read_index;
}