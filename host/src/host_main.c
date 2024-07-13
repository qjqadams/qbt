#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "debug_log.h"

extern void hci_test(void);

void host_main(void)
{
    hci_test();
    // host stack init
    DBG_IPRINTF("host_main finished!!!\n");
}