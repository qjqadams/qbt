#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "l2cap_ui.h"
#include "port_ui.h"

static void gap_req_cb(void *original_param, gap_req_result_t *result);

static hci_evt_handler_node_t hci_handler_node = {0};
static gap_evt_handler_node_t gap_evt_handler_node = {0};
static gap_peripheral_context_t gap_peripheral_context = {0};
static gap_handle_t peripheral_handle = NULL;
static gap_req_node_t gap_req_node = {0};
static l2cap_channel_handle_t channel_handle = NULL;
static l2cap_channel_node_t l2cap_channel_node = {0};
static l2cap_req_node_t l2cap_req_node = {0};
static uint8_t buffer[L2CAP_RECEIVE_BUFFER_SIZE] = {0x10, 0x01, 0x00, 0xFF, 0xFF, 0x00, 0x28};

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

static void gap_req_cb(void *original_param, gap_req_result_t *result)
{
    if(result->id == GAP_REQ_PERIPHERAL_MODES_ENTER) {
        DBG_IPRINTF("GAP_REQ_PERIPHERAL_MODES_ENTER status=0x%x\n", result->status);
    }
    else if(result->id == GAP_REQ_PERIPHERAL_MODES_EXIT) {
        DBG_IPRINTF("GAP_REQ_PERIPHERAL_MODES_EXIT status=0x%x\n", result->status);
    }
}

static void l2cap_req_cb(void *original_param, l2cap_req_result_t *result)
{
    if(result->id == L2CAP_REQ_SEND) {
        DBG_IPRINTF("L2CAP_REQ_SEND status=0x%x\n", result->status);
    }
}

static void l2cap_channel_connected_cb(void *original_param, uint16_t send_mtu, uint16_t receive_mtu)
{
    DBG_IPRINTF("send_mtu=0x%x receive_mtu=0x%x\n", send_mtu, receive_mtu);
    l2cap_req_node.id = L2CAP_REQ_SEND;
    l2cap_req_node.cb = l2cap_req_cb;
    l2cap_req_node.original_param = NULL;
    l2cap_req_node.param.send.channel_handle = channel_handle;
    l2cap_req_node.param.send.data = buffer;
    l2cap_req_node.param.send.len = sizeof(buffer);
    l2cap_req(&l2cap_req_node);
}

static void l2cap_channel_received_cb(void *original_param, uint8_t *data, uint16_t data_len)
{
    DBG_IPRINTF("data=0x%x 0x%x 0x%x 0x%x data_len=0x%x\n", data[0], data[1], data[2], data[3], data_len);
}

void l2cap_test(void)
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
    l2cap_init();
    l2cap_channel_node.gap_handle = peripheral_handle;
    l2cap_channel_node.PSM = PSM_ATT;
    l2cap_channel_node.Local_Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
    l2cap_channel_node.Send_MTU = L2CAP_RECEIVE_BUFFER_SIZE;
    l2cap_channel_node.mode = L2CAP_MODE_BASIC_L2CAP;
    l2cap_channel_node.connected_param = NULL;
    l2cap_channel_node.connected_cb = l2cap_channel_connected_cb;
    l2cap_channel_node.received_param = NULL;
    l2cap_channel_node.received_cb = l2cap_channel_received_cb;
    channel_handle = l2cap_channel_add(&l2cap_channel_node);
    DBG_IPRINTF("l2cap_test finished!!!\n");
}