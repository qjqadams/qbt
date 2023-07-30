#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "port_ui.h"

#define HCI_EVENT(event_id)  ((0<<16) | event_id)
#define GAP_EVENT(event_id)  ((0<<16) | event_id)

static gap_handler_node_t handler_node;
static uint8_t gap_role_handle = 0;

void gap_test_async_cb(void *param)
{
    uint32_t event = (uint32_t)(uintptr_t)param;
    switch(event) {
    case GAP_EVENT(GAP_EVT_OPENED):
        DBG_IPRINTF("handle GAP_EVT_OPENED\n");
        if(gap_role_create(GAP_PERIPHERAL_ROLE, &gap_role_handle)) {
            gap_peripheral_modes_t peripheral_modes = {0};

            peripheral_modes.discovery_mode = GAP_LIMITED_DISCOVERABLE_MODE;
            peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
            peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
            if(!gap_peripheral_modes_enter(gap_role_handle, &peripheral_modes, (uint8_t *)"qjq_test")) {
                DBG_WPRINTF("gap_peripheral_modes_enter failed!!!\n", event);
            }
        }
        else {
            DBG_WPRINTF("gap_role_create failed!!!\n", event);
        }
        break;
    case GAP_EVENT(GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED):
            if(!gap_peripheral_modes_exit(gap_role_handle)) {
                DBG_WPRINTF("gap_peripheral_modes_exit failed!!!\n", event);
            }
        break;
    case GAP_EVENT(GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED): {
        gap_peripheral_modes_t peripheral_modes = {0};

        peripheral_modes.discovery_mode = GAP_LIMITED_DISCOVERABLE_MODE;
        peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
        peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
        if(!gap_peripheral_modes_enter(gap_role_handle, &peripheral_modes, (uint8_t *)"qjq_test")) {
            DBG_WPRINTF("gap_peripheral_modes_enter failed!!!\n", event);
        }
    }
        break;
    default:
        DBG_WPRINTF("gap_test_async_cb: unkonw event_id!!!\n", event);
        break;
    }
}

static void gap_test_timeout_cb(void *param)
{
    port_async_call_func(gap_test_async_cb, param);
}

static void gap_events_handle(uint16_t event_id, void *param)
{
    if(event_id == GAP_EVT_OPENED) {
        DBG_IPRINTF("GAP_EVT_OPENED\n");
        port_async_call_func(gap_test_async_cb, (void *)(uintptr_t)event_id);
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED\n");
        // port_add_timer(20000, gap_test_timeout_cb, (void *)(uintptr_t)event_id);
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED\n");
        port_add_timer(20000, gap_test_timeout_cb, (void *)(uintptr_t)event_id);
    }
}

void gap_test(void)
{
    hci_init(TRANSPORT_H4);
    gap_init();
    handler_node.handle = gap_events_handle;
    gap_event_handler_register(&handler_node);
    DBG_IPRINTF("gap_test finished!!!\n");
}