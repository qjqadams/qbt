#include <stddef.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gap_ui.h"
#include "port_ui.h"

static gap_events_handler_node_t gap_events_handler_node = {0};

static void gap_events_handle(gap_event_id_t event_id, void *param, void *original_param)
{
    if(event_id == GAP_EVT_OPENED) {
        DBG_IPRINTF("GAP_EVT_OPENED\n");
    }
}

void gap_test(void)
{
    hci_init(TRANSPORT_H4);
    gap_init();
    gap_events_handler_node.original_param = NULL;
    gap_events_handler_node.handle = gap_events_handle;
    gap_events_handler_register(&gap_events_handler_node);
    DBG_IPRINTF("gap_test finished!!!\n");
}