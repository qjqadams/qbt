#include <stddef.h>
#include "port_ui.h"
#include "debug_log.h"


void debug_log_test_cb(void *param)
{
    static unsigned char cnt = 0;
    dbg_printf("debug_log_test: %x %s %c\n", cnt++, "string", 'C');
    port_add_timer(1000, debug_log_test_cb, NULL);
}

void debug_log_test(void)
{
    port_add_timer(1000, debug_log_test_cb, NULL);
}