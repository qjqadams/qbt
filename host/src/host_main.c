#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "debug_log.h"

extern void hci_test(void);
extern void hci_out_test(void);
extern void gap_test(void);
extern void l2cap_test(void);

void host_main(void)
{
    l2cap_test();
    // host stack init
    DBG_IPRINTF("host_main finished!!!\n");
}