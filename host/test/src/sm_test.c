#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "l2cap_ui.h"
#include "att_ui.h"
#include "gatt_ui.h"
#include "gatt_ui.h"
#include "sm_ui.h"

static gap_peripheral_context_t gap_peripheral_context = {0};
static gap_handle_t peripheral_handle = NULL;
static gap_req_node_t gap_req_node = {0};
static gatt_connection_resource_t gatt_connection_resource = {0};
static gatt_evt_handler_node_t gatt_evt_handler_node = {0};
static sm_connection_resource_t sm_connection_resource = {0};
// static sm_evt_handler_node_t sm_evt_handler_node = {0};


static void gap_req_cb(void *original_param, gap_req_result_t *result)
{
    if(result->id == GAP_REQ_PERIPHERAL_MODES_ENTER) {
        DBG_IPRINTF("GAP_REQ_PERIPHERAL_MODES_ENTER status=0x%x\n", result->status);
    }
    else if(result->id == GAP_REQ_PERIPHERAL_MODES_EXIT) {
        DBG_IPRINTF("GAP_REQ_PERIPHERAL_MODES_EXIT status=0x%x\n", result->status);
    }
}

static void gatt_evt_handle(gatt_evt_id_t evt_id, gatt_evt_param_t *evt_param, void *original_param)
{
    if(evt_id == GATT_EVT_OPENED) {
        DBG_IPRINTF("GATT_EVT_OPENED: gap_handle=0x%x\n", evt_param->opened.gap_handle);
    }
}

void sm_test(void)
{
    hci_init(TRANSPORT_H4);
    gap_init();
    peripheral_handle = gap_peripheral_add(&gap_peripheral_context);
    gap_peripheral_init(peripheral_handle);
    gap_req_node.id = GAP_REQ_PERIPHERAL_MODES_ENTER;
    gap_req_node.param.peripheral_modes_enter.peripheral_handle = peripheral_handle;
    gap_req_node.param.peripheral_modes_enter.peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
    gap_req_node.param.peripheral_modes_enter.peripheral_modes.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
    gap_req_node.param.peripheral_modes_enter.peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
    gap_req_node.param.peripheral_modes_enter.generation_mode = GAP_ADDRESS_GENERATION_MODE_PUBLIC;
    memcpy(gap_req_node.param.peripheral_modes_enter.Device_Name, "qjq", sizeof("qjq"));
    gap_req_node.param.peripheral_modes_enter.Additional_Advertising_Data = NULL;
    gap_req_node.param.peripheral_modes_enter.Additional_Advertising_Data_Len = 0;
    gap_req_node.cb = gap_req_cb;
    gap_req_node.original_param = NULL; 
    gap_req(&gap_req_node);
    l2cap_init();
    att_init();
    gatt_init();
    gatt_connection_resource_add(&gatt_connection_resource, peripheral_handle);
    gatt_evt_handler_node.handle = gatt_evt_handle;
    gatt_evt_handler_node.original_param = NULL;
    gatt_evt_handler_register(&gatt_evt_handler_node);
    sm_init();
    sm_connection_resource_add(&sm_connection_resource, peripheral_handle);
    // sm_evt_handler_register(&gatt_evt_handler_node);
}