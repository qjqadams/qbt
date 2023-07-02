#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "gap_ui.h"

void gap_test(void)
{
    hci_init(TRANSPORT_H4);

    DBG_IPRINTF("gap_test finished!!!\n");
}