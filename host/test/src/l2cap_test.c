#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "l2cap_ui.h"
#include "port_ui.h"

#define ATT_MTU_DEFAULT  (23)

static gap_events_handler_node_t gap_events_handler_node = {0};
static gap_peripheral_context_t peripheral_context = {0};
static uint8_t peripheral_handle = 0;
static gap_peripheral_modes_t peripheral_modes = {0};
static uint8_t l2cap_channel_receive_buffer[ATT_MTU_DEFAULT];
// static uint8_t l2cap_channel_send_buffer[ATT_MTU_DEFAULT];
static l2cap_channel_node_t l2cap_channel_node = {0};

static void l2cap_sent_cb(void *param)
{

}

static void l2cap_received_cb(void *param, uint8_t *channel_data, uint16_t data_len)
{
    DBG_IPRINTF("data_len=0x%x channel_data=0x%x 0x%x 0x%x 0x%x\r\n", data_len, channel_data[0], channel_data[1], channel_data[2], channel_data[3]);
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
    }
    else if(event_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        gap_evt_peripheral_connected_param_t *event_param = param;
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_CONNECTED: peripheral_handle=0x%x Connection_Handle=0x%x peer_device_address_type=0x%x peer_device_address=%x:%x:%x:%x:%x:%x\n"
            , event_param->peripheral_handle, event_param->Connection_Handle, event_param->peer_device_address_type, event_param->peer_device_address[5], event_param->peer_device_address[4]
            , event_param->peer_device_address[3], event_param->peer_device_address[2], event_param->peer_device_address[1], event_param->peer_device_address[0]);
        l2cap_channel_node.Connection_Handle = event_param->Connection_Handle;
        l2cap_channel_node.Local_Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
        l2cap_channel_node.Peer_Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
        l2cap_channel_node.mode = L2CAP_MODE_BASIC_L2CAP;
        l2cap_channel_node.MTU = ATT_MTU_DEFAULT;
        l2cap_channel_node.MPS = ATT_MTU_DEFAULT;
        l2cap_channel_node.sent_param = NULL;
        l2cap_channel_node.sent_cb = l2cap_sent_cb;
        l2cap_channel_node.receive_data = l2cap_channel_receive_buffer;
        l2cap_channel_node.received_param = NULL;
        l2cap_channel_node.received_cb = l2cap_received_cb;
        l2cap_channel_register(&l2cap_channel_node);
    }
    else if(event_id == GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED) {
        DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED\n");
    }
}

void l2cap_test(void)
{
    hci_init(TRANSPORT_H4);
    gap_init();
    gap_events_handler_node.original_param = NULL;
    gap_events_handler_node.handle = gap_events_handle;
    gap_events_handler_register(&gap_events_handler_node);
    l2cap_init();
    DBG_IPRINTF("l2cap_test finished!!!\n");
}