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
static gap_msg_node_t gap_msg_node = {0};
// att
static att_context_t att_context = {0};
static uint8_t att_context_handle = 0;
// gatt
static gatt_server_context_t gatt_server_context = {0};
uint8_t gatt_server_handle = 0;

static void gap_msg_cb(void *cb_param, gap_msg_result_t *result)
{
    gap_msg_id_t msg_id = (gap_msg_id_t)(uintptr_t)cb_param;

    if(msg_id == GAP_MSG_PERIPHERAL_MODES_ENTER) {
        DBG_IPRINTF("GAP_MSG_PERIPHERAL_MODES_ENTER finished! status=0x%x\n", result->peripheral_modes_enter.status);
    }
}

static void gap_events_handle(gap_event_id_t event_id, void *param, void *original_param)
{
    if(event_id == GAP_EVT_OPENED) {
        DBG_IPRINTF("GAP_EVT_OPENED\n");
        gap_msg_node.id = GAP_MSG_PERIPHERAL_MODES_ENTER;
        gap_msg_node.param.peripheral_modes_enter.Device_Name = (uint8_t *)"qjq_bt";
        gap_msg_node.param.peripheral_modes_enter.peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
        gap_msg_node.param.peripheral_modes_enter.peripheral_modes.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
        gap_msg_node.param.peripheral_modes_enter.peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
        gap_msg_node.param.peripheral_modes_enter.generation_mode = GAP_ADDRESS_GENERATION_MODE_PUBLIC;
        gap_msg_node.cb = gap_msg_cb;
        gap_msg_node.cb_param = (void *)(uintptr_t)GAP_MSG_PERIPHERAL_MODES_ENTER;
        gap_msg_push(&gap_msg_node);
    }
    else if(event_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_CONNECTED\n");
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
    // 角色关联
    gap_peripheral_alloc(&peripheral_handle, &peripheral_context);
    att_alloc(&att_context_handle, &att_context);
    gatt_server_alloc(&gatt_server_handle, &gatt_server_context);
    gap_peripheral_init(peripheral_handle);
    att_init(att_context_handle, peripheral_handle, GAP_ROLE_PERIPHERAL);
    gatt_server_init(gatt_server_handle, att_context_handle);
    DBG_IPRINTF("att_test finished!!!\n");
}