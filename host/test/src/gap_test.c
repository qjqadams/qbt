#include <stddef.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gap_ui.h"
#include "port_ui.h"

static gap_events_handler_node_t gap_events_handler_node = {0};
static gap_peripheral_context_t peripheral_context = {0};
static uint8_t peripheral_handle = 0;
static gap_peripheral_modes_t peripheral_modes = {0};

void gap_test_timer_cb(void *param)
{
    gap_peripheral_modes_exit(peripheral_handle);
}

static void gap_events_handle(gap_event_id_t event_id, void *param, void *original_param)
{
    if(event_id == GAP_EVT_OPENED) {
        DBG_IPRINTF("GAP_EVT_OPENED\n");
        gap_peripheral_create(&peripheral_handle, &peripheral_context);
        peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
        peripheral_modes.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
        peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
        gap_peripheral_modes_enter(peripheral_handle, &peripheral_modes, GAP_ADDRESS_GENERATION_MODE_PUBLIC, NULL, (uint8_t *)"qjq_bt");
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED\n");
        port_add_timer(4000, gap_test_timer_cb, NULL);
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED\n");
        peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
        peripheral_modes.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
        peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
        gap_peripheral_modes_enter(peripheral_handle, &peripheral_modes, GAP_ADDRESS_GENERATION_MODE_PUBLIC, NULL, (uint8_t *)"qjq_bt");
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