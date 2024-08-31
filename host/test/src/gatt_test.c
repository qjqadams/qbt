#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "l2cap_ui.h"
#include "att_ui.h"
#include "gatt_ui.h"

// gap
static gap_events_handler_node_t gap_events_handler_node = {0};
static gap_peripheral_context_t peripheral_context = {0};
static uint8_t peripheral_handle = 0;
static gap_peripheral_modes_t peripheral_modes = {0};
// att
static att_context_t att_context = {0};
static uint8_t att_context_handle = 0;
// gatt
static gatt_server_context_t gatt_server_context = {0};
uint8_t gatt_server_handle = 0;

static void gap_events_handle(gap_event_id_t event_id, void *param, void *original_param)
{
    if(event_id == GAP_EVT_OPENED) {
        DBG_IPRINTF("GAP_EVT_OPENED\n");
        gap_peripheral_create(&peripheral_handle, &peripheral_context);
        att_alloc(&att_context_handle, &att_context);
        att_init(att_context_handle, peripheral_handle, GAP_ROLE_PERIPHERAL);
        gatt_server_alloc(&gatt_server_handle, &gatt_server_context);
        gatt_server_init(gatt_server_handle, att_context_handle);
        peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
        peripheral_modes.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
        peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
        gap_peripheral_modes_enter(peripheral_handle, &peripheral_modes, GAP_ADDRESS_GENERATION_MODE_PUBLIC, NULL, (uint8_t *)"qjq_bt");
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED\n");
    }
    else if(event_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_CONNECTED\n");
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED\n");
    }
}

void gatt_test(void)
{
    hci_init(TRANSPORT_H4);
    gap_init();
    gap_events_handler_node.original_param = NULL;
    gap_events_handler_node.handle = gap_events_handle;
    gap_events_handler_register(&gap_events_handler_node);
    l2cap_init();
    gatt_init();
    DBG_IPRINTF("att_test finished!!!\n");
}