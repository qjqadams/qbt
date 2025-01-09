#include <stddef.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gap_ui.h"
#include "port_ui.h"

static void gap_req_cb(void *original_param, gap_req_result_t *result);

static hci_evt_handler_node_t hci_handler_node = {0};
static gap_evt_handler_node_t gap_evt_handler_node = {0};
static gap_peripheral_context_t gap_peripheral_context = {0};
static gap_handle_t peripheral_handle = NULL;
static gap_req_node_t gap_req_node = {0};

static void hci_evt_handler(hci_evt_id_t evt_id, hci_evt_param_t *event_param, void *original_param)
{
    if(evt_id == HCI_EVT_OPENED) {
        DBG_IPRINTF("HCI_EVT_OPENED\n");
    }
    else if(evt_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        DBG_IPRINTF("HCI_EVT_EVENT_PACKET_RECEIVED\n");
    }
}

static void gap_evt_handler(gap_evt_id_t evt_id, gap_evt_param_t *evt_param, void *original_param)
{
    if(evt_id == GAP_EVT_OPENED) {
        DBG_IPRINTF("GAP_EVT_OPENED\n");
    }
    else if(evt_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_CONNECTED\n");
    }
}

static void timeout_cb0(void *param)
{
    gap_req_node.id = GAP_REQ_PERIPHERAL_MODES_EXIT;
    gap_req_node.param.peripheral_modes_exit.peripheral_handle = peripheral_handle;
    gap_req_node.cb = gap_req_cb;
    gap_req_node.original_param = NULL; 
    gap_req(&gap_req_node);
}

static void timeout_cb1(void *param)
{
    static uint8_t i = 0;
    uint8_t name[] = {'q', 'j', 'q', '0'};

    if(i < 10) {
        name[3] += i;
        gap_req_node.id = GAP_REQ_PERIPHERAL_MODES_ENTER;
        gap_req_node.param.peripheral_modes_enter.peripheral_handle = peripheral_handle;
        gap_req_node.param.peripheral_modes_enter.peripheral_modes.bonding_mode = GAP_BONDABLE_MODE;
        gap_req_node.param.peripheral_modes_enter.peripheral_modes.discovery_mode = GAP_GENERAL_DISCOVERABLE_MODE;
        gap_req_node.param.peripheral_modes_enter.peripheral_modes.connection_mode = GAP_UNDIRECTED_CONNECTABLE_MODE;
        gap_req_node.param.peripheral_modes_enter.generation_mode = GAP_ADDRESS_GENERATION_MODE_PUBLIC;
        memcpy(gap_req_node.param.peripheral_modes_enter.Device_Name, name, sizeof(name));
        gap_req_node.param.peripheral_modes_enter.Additional_Advertising_Data = NULL;
        gap_req_node.param.peripheral_modes_enter.Additional_Advertising_Data_Len = 0;
        gap_req_node.cb = gap_req_cb;
        gap_req_node.original_param = NULL; 
        gap_req(&gap_req_node);
    }
    i++;
}

static void gap_req_cb(void *original_param, gap_req_result_t *result)
{
    if(result->id == GAP_REQ_PERIPHERAL_MODES_ENTER) {
        DBG_IPRINTF("GAP_REQ_PERIPHERAL_MODES_ENTER status=0x%x\n", result->status);
        port_add_timer(5000, timeout_cb0, NULL);
    }
    else if(result->id == GAP_REQ_PERIPHERAL_MODES_EXIT) {
        DBG_IPRINTF("GAP_REQ_PERIPHERAL_MODES_EXIT status=0x%x\n", result->status);
        port_add_timer(5000, timeout_cb1, NULL);
    }
}

void gap_test(void)
{
    hci_init(TRANSPORT_H4);
    hci_handler_node.original_param = NULL;
    hci_handler_node.handle = hci_evt_handler;
    hci_evt_handler_register(&hci_handler_node);
    gap_init();
    gap_evt_handler_node.original_param = NULL;
    gap_evt_handler_node.handle = gap_evt_handler;
    gap_evt_handler_register(&gap_evt_handler_node);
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
    DBG_IPRINTF("gap_test finished!!!\n");
}