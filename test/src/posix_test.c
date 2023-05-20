#include <stdio.h>
#include "port_ui.h"

typedef struct timer_param_s{
    unsigned int timeout;
    void *param;
} timer_param_t ;

timer_param_t param0 = {0};
timer_param_t param1 = {0};
timer_param_t param2 = {0};
timer_param_t param3 = {0};
timer_param_t param4 = {0};

void posix_test_cb(void *param);

void posix_test_async_func(void *param)
{
    timer_param_t *p = (timer_param_t *)param;

    port_add_timer(p->timeout, posix_test_cb, p);
    printf("posix_test_async_func: %s\n", (char *)p->param);
}

void posix_test_cb(void *param)
{
    // timer_param_t *p = (timer_param_t *)param;

    port_async_call_func(posix_test_async_func, param);
    // printf("posix_test_cb: %s\n", (char *)p->param);
}

void posix_test_init(void)
{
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