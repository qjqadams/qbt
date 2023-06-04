#include "port_ui.h"
#include "debug_log.h"

extern void hci_test(void);
extern void hci_out_test(void);

void host_main(void)
{
    hci_test();
    // host stack init
    dbg_printf("host_main finished!!!\n");
}