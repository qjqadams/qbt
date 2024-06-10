#include <stddef.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "port_ui.h"

static gap_events_handler_node_t gap_events_handler_node = {0};

// gap peripheral 0
static gap_peripheral_events_handler_node_t peripheral_events_handler_node0 = {0};
static gap_peripheral_context_t gap_peripheral_context0 = {0};
static uint8_t gap_peripheral_handle0 = 0;
static gap_peripheral_modes_t gap_peripheral_modes0 = {0};

// gap peripheral 0
static gap_peripheral_events_handler_node_t peripheral_events_handler_node1 = {0};
static gap_peripheral_context_t gap_peripheral_context1 = {0};
static uint8_t gap_peripheral_handle1 = 0;
static gap_peripheral_modes_t gap_peripheral_modes1 = {0};

void gap_peripheral_events_handle_test(uint16_t event_id, void *event_param, void *original_param)
{
    uint8_t peripheral_handle = (uint8_t)(uintptr_t)original_param;

    DBG_IPRINTF("event_id=0x%x peripheral_handle=0x%x\r\n", event_id, peripheral_handle);
    if(event_id == GAP_PERIPHERAL_EVT_MODES_ENTER_FINISHED) {
        DBG_IPRINTF("GAP_PERIPHERAL_EVT_MODES_ENTER_FINISHED\r\n");
    }
    else if(event_id == GAP_PERIPHERAL_EVT_MODES_EXIT_FINISHED) {
        DBG_IPRINTF("GAP_PERIPHERAL_EVT_MODES_EXIT_FINISHED\r\n");
    }
    else if(event_id == GAP_PERIPHERAL_EVT_MODES_EXITED) {
        DBG_IPRINTF("GAP_PERIPHERAL_EVT_MODES_EXITED\r\n");
    }
    else if(event_id == GAP_PERIPHERAL_EVT_DISCONNECTED) {
        DBG_IPRINTF("GAP_PERIPHERAL_EVT_DISCONNECTED\r\n");
    }
    else if(event_id == GAP_PERIPHERAL_EVT_CONNECTED) {
        DBG_IPRINTF("GAP_PERIPHERAL_EVT_CONNECTED\r\n");
        if(peripheral_handle == gap_peripheral_handle0) {
            gap_peripheral_create(&gap_peripheral_handle1, &gap_peripheral_context1);
            peripheral_events_handler_node1.original_param = (void *)(uintptr_t)gap_peripheral_handle1;
            peripheral_events_handler_node1.handle = gap_peripheral_events_handle_test;
            gap_peripheral_events_handler_register(gap_peripheral_handle1, &peripheral_events_handler_node1);
            gap_peripheral_modes1.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
            gap_peripheral_modes1.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
            gap_peripheral_modes1.bonding_mode = GAP_BONDABLE_MODE;
            gap_peripheral_modes_enter(gap_peripheral_handle1, &gap_peripheral_modes1, 0, NULL, (uint8_t *)"qjq_test1");
        }
    }
}


static void gap_events_handle(uint16_t event_id, void *param, void *original_param)
{
    if(event_id == GAP_EVT_OPENED) {
        DBG_IPRINTF("GAP_EVT_OPENED\n");
        gap_peripheral_create(&gap_peripheral_handle0, &gap_peripheral_context0);
        peripheral_events_handler_node0.original_param = (void *)(uintptr_t)gap_peripheral_handle0;
        peripheral_events_handler_node0.handle = gap_peripheral_events_handle_test;
        gap_peripheral_events_handler_register(gap_peripheral_handle0, &peripheral_events_handler_node0);
        gap_peripheral_modes0.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
        gap_peripheral_modes0.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
        gap_peripheral_modes0.bonding_mode = GAP_BONDABLE_MODE;
        gap_peripheral_modes_enter(gap_peripheral_handle0, &gap_peripheral_modes0, 0, NULL, (uint8_t *)"qjq_test0");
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