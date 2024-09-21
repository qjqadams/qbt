#include <stdio.h>
#include "port_ui.h"
#include "ring_buffer_ui.h"

typedef struct timer_param_s{
    uint32_t timeout;
    void *param;
} timer_param_t ;

timer_param_t param0 = {0};
timer_param_t param1 = {0};
timer_param_t param2 = {0};
timer_param_t param3 = {0};
timer_param_t param4 = {0};
ring_buffer_t posix_rbuf = {0};
uint8_t posix_buf[64] = {0};

void posix_test_cb(void *param);

void posix_test_async_func(void **params)
{
    timer_param_t *p = (timer_param_t *)params[0];
    uint8_t buf[7] = {0};
    uint16_t real_len = 0;

    port_add_timer(p->timeout, posix_test_cb, p);
    // printf("posix_test_async_func: %s\n", (uint8_t *)p->param);
    if(params[0] == &param4) {
        real_len = ring_buffer_read(&posix_rbuf, buf, 5);
        if(real_len) {
            buf[real_len] = '\n';
            buf[real_len + 1] = '\0';
            printf("%s", (uint8_t *)buf);
        }
        else {
            printf("read 0 byte\n");
        }
    }
    else if(params[0] == &param0) {
        real_len = ring_buffer_write(&posix_rbuf, (uint8_t *)"12345678", 8);
        if(real_len == 8) {
            printf("write 8 byte ok\n");
        }
        else {
            printf("write 8 byte failed %d\n", real_len);
        }
    }

}

void posix_test_cb(void *param)
{
    port_async_call_func(posix_test_async_func, 1, &param);
}

void posix_test_init(void)
{
    if(ring_buffer_init(&posix_rbuf, posix_buf, sizeof(posix_buf))) {
        printf("ring_buffer_init error!!!");
    }
    param0.param = "I am 1000";
    param0.timeout = 1000;
    port_add_timer(param0.timeout, posix_test_cb, &param0);
    param1.param = "I am 2000";
    param1.timeout = 2000;
    port_add_timer(param1.timeout, posix_test_cb, &param1);
    param2.param = "I am 3000";
    param2.timeout = 3000;
    port_add_timer(param2.timeout, posix_test_cb, &param2);
    param3.param = "I am 4000";
    param3.timeout = 4000;
    port_add_timer(param3.timeout, posix_test_cb, &param3);
    param4.param = "I am 5000";
    param4.timeout = 5000;
    port_add_timer(param4.timeout, posix_test_cb, &param4);
}
