#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "l2cap_common.h"
#include "l2cap_packet.h"
#include "l2cap_events.h"
#include "hci_ui.h"
#include "port_ui.h"

typedef struct l2cap_context_s {
    uint16_t send_len;
    uint16_t wait_send_len;
    uint16_t acl_max_len;
    uint8_t send_data[L2CAP_CHANNEL_TRANSPORT_BUFFER_SIZE];
    hci_acl_notification_node_t notification_node;
    hci_events_handler_node_t hci_events_handler_node;
    node_t *channel_list;
    node_t *events_handler_list;
    node_t *can_send_notification_list;
    l2cap_channel_handle_t sm_channel_handle;
} l2cap_context_t;
static l2cap_context_t l2cap_context = {0};

uint8_t l2cap_events_handler_register(l2cap_events_handler_node_t *node)
{
    if(!add_node_to_tail(&l2cap_context.events_handler_list, (node_t *)node)) {
        return false;
    }
    return true;
}

uint8_t l2cap_channel_register(l2cap_channel_node_t *node)
{
    if(!add_node_to_tail(&l2cap_context.channel_list, (node_t *)node)) {
        return false;
    }
    return true;
}

static l2cap_channel_node_t *l2cap_channel_find(uint16_t Connection_Handle, uint16_t Channel_ID)
{
    node_t *node_tmp = l2cap_context.channel_list;
    l2cap_channel_node_t *channel_node = NULL;

    while(node_tmp) {
        channel_node = (l2cap_channel_node_t *)node_tmp;
        if((channel_node->Connection_Handle == Connection_Handle) && (channel_node->Channel_ID == Channel_ID)) {
            return channel_node;
        }
        node_tmp = node_tmp->next;
    }
    return NULL;
}

static void l2cap_call_channel_handler(l2cap_channel_node_t *channel_node, uint8_t *channel_data, uint16_t data_len)
{
    if(channel_node->Channel_ID == L2CAP_CID_LE_SIGNALING_CHANNEL) {
        // signaling channel
    }
    else {
        if(channel_node) {
            channel_node->handle(channel_node->Connection_Handle, channel_node->Channel_ID, channel_data, data_len);
        }
    }
}

static uint8_t l2cap_can_send_now(void)
{
    return l2cap_context.wait_send_len ? false : true;
}

static void l2cap_try_to_send_next(void)
{
    l2cap_can_send_notification_node_t *notification_node = NULL;

    notification_node = (l2cap_can_send_notification_node_t *)l2cap_context.can_send_notification_list;
    while(notification_node) {
        if(notification_node->can_send(notification_node->can_send_param) && l2cap_can_send_now()) {
            remove_node_form_list(&l2cap_context.can_send_notification_list, (node_t *)notification_node);
            notification_node->cb(notification_node->cb_param);
        }
        else {
            notification_node = (l2cap_can_send_notification_node_t *)notification_node->next;
        }
    }
}

static void l2cap_hci_acl_can_send_notification_cb(void *param)
{
    hci_acl_packet_t *acl_packet = NULL;
    uint16_t real_send_len = 0;
    uint16_t Connection_Handle = (uint16_t)(uintptr_t)param;

    DBG_IPRINTF("Connection_Handle=0x%x\n", Connection_Handle);
    // Fragmentation
    acl_packet = hci_acl_send_buffer_get();
    acl_packet->header.Handle = Connection_Handle;
    acl_packet->header.BC = 0x00;
    if(l2cap_context.wait_send_len == l2cap_context.send_len) {
        // first acl packet of host to controller
        acl_packet->header.PB = 0x00;
    }
    else if(l2cap_context.wait_send_len < l2cap_context.send_len) {
        // continue acl packet of host to controller
        acl_packet->header.PB = 0x01;
    }
    else {
        DBG_ASSERT(false);
    }
    real_send_len = l2cap_context.acl_max_len > l2cap_context.wait_send_len 
        ? l2cap_context.wait_send_len : l2cap_context.acl_max_len;
    memcpy(acl_packet->Data, l2cap_context.send_data + l2cap_context.send_len - l2cap_context.wait_send_len, real_send_len);
    l2cap_context.wait_send_len -= real_send_len;
    acl_packet->header.Data_Total_Length = real_send_len;
    hci_acl_packet_send(acl_packet);
    if(l2cap_context.wait_send_len) {
        l2cap_context.notification_node.Connection_Handle = Connection_Handle;
        l2cap_context.notification_node.cb = l2cap_hci_acl_can_send_notification_cb;
        l2cap_context.notification_node.param = (void *)(uintptr_t)Connection_Handle;
        hci_acl_can_send_notification_add(&l2cap_context.notification_node);
    }
    else {
        // l2cap packet sent
        l2cap_context.send_len = 0;
        // try send next
        l2cap_try_to_send_next();
    }
}

uint16_t l2cap_send_buffer_len_get(void)
{
    return sizeof(l2cap_context.send_data) - sizeof(((l2cap_b_frame_packet_t *)0)->header);
}

uint8_t *l2cap_send_buffer_get(void)
{
    return l2cap_context.send_data + sizeof(((l2cap_b_frame_packet_t *)0)->header);
}

void l2cap_packet_send(uint16_t Connection_Handle, uint16_t Channel_ID, uint8_t *data, uint16_t data_len)
{
    l2cap_b_frame_packet_t *packet = (l2cap_b_frame_packet_t *)l2cap_context.send_data;

    DBG_IPRINTF("Connection_Handle=0x%x Channel_ID=0x%x data=0x%x 0x%x data_len=0x%x\n", Connection_Handle, Channel_ID, data[0], data[1], data_len);
    if(l2cap_can_send_now() && (packet->Information_Payload == data) 
        && (data_len <= (sizeof(l2cap_context.send_data) - sizeof(packet->header)))) {
        // send packet now
        if(data_len > (sizeof(l2cap_context.send_data) - sizeof(packet->header))) {
            DBG_ASSERT(false);
        }
        l2cap_context.send_len = sizeof(packet->header) + data_len;
        l2cap_context.wait_send_len = l2cap_context.send_len;
        packet->header.Channel_ID = Channel_ID;
        packet->header.PDU_Length = data_len;
        memcpy(packet->Information_Payload, data, data_len);
        l2cap_context.notification_node.Connection_Handle = Connection_Handle;
        l2cap_context.notification_node.cb = l2cap_hci_acl_can_send_notification_cb;
        l2cap_context.notification_node.param = (void *)(uintptr_t)Connection_Handle;
        hci_acl_can_send_notification_add(&l2cap_context.notification_node);
    }
    else {
        DBG_EPRINTF("l2cap_packet_send: Can't send now!!!\n");
    }
}

static void l2cap_can_send_notification_add_async(l2cap_can_send_notification_node_t *notification_node)
{
    if(l2cap_can_send_now() && notification_node->can_send(notification_node->can_send_param)) {
        notification_node->cb(notification_node->cb_param);
        // No packet may be sent in the callback so try to send the next packet
        l2cap_try_to_send_next();
    }
    else {
        if(!add_node_to_tail(&l2cap_context.can_send_notification_list, (node_t *)notification_node)) {
            DBG_WPRINTF("l2cap_can_send_notification_add: add_node_to_tail failed!!! cb=0x%x\n", notification_node->cb);
        }
    }
}

void l2cap_can_send_notification_add(l2cap_can_send_notification_node_t *notification_node)
{
    // Asynchronous call required
    port_async_call_func((void *)l2cap_can_send_notification_add_async, notification_node);
}

static void l2cap_hci_events_handler(uint16_t event_id, void *param)
{
    DBG_IPRINTF("l2cap_hci_events_handler: event_id=0x%x\n", event_id);
    if(event_id == HCI_EVT_OPENED) {
        l2cap_context.acl_max_len = hci_acl_max_len_get();
    }
    else if(event_id == HCI_EVT_ACL_PACKET_RECEIVED) {
        hci_acl_packet_t *acl_packet = (hci_acl_packet_t *)param;
        l2cap_b_frame_packet_t *l2cap_packet = (l2cap_b_frame_packet_t *)acl_packet->Data;
        l2cap_channel_node_t *channel_node = NULL;

        channel_node = l2cap_channel_find(acl_packet->header.Handle, l2cap_packet->header.Channel_ID);
        if(channel_node) {
            // Recombination
            DBG_IPRINTF("l2cap_hci_events_handler: Data_Total_Length=0x%x L2CAP_CHANNEL_TRANSPORT_BUFFER_SIZE=0x%x wait_receive_len=0x%x\n"
                , acl_packet->header.Data_Total_Length, sizeof(l2cap_context.send_data), channel_node->wait_receive_len);
            if(acl_packet->header.Data_Total_Length <= (sizeof(l2cap_context.send_data) - channel_node->wait_receive_len)) {
                if(acl_packet->header.PB == 0x02) {
                    // first acl packet of controller to host
                    if(!channel_node->wait_receive_len) {
                        channel_node->receive_len = l2cap_packet->header.PDU_Length + sizeof(l2cap_packet->header);
                        channel_node->wait_receive_len = channel_node->receive_len;
                    }
                    else {
                        DBG_ASSERT(false);
                    }
                }
                else if(acl_packet->header.PB == 0x01){
                    // continue acl packet of controller to host
                    // nothing to do
                }
                else {
                    DBG_ASSERT(false);
                }
                memcpy(channel_node->receive_data + (channel_node->receive_len - channel_node->wait_receive_len), acl_packet->Data, acl_packet->header.Data_Total_Length);
                channel_node->wait_receive_len = channel_node->receive_len - acl_packet->header.Data_Total_Length;
                DBG_IPRINTF("l2cap_hci_events_handler: wait_receive_len=0x%x receive_len=0x%x Data_Total_Length=0x%x\n"
                    , channel_node->wait_receive_len, channel_node->receive_len, acl_packet->header.Data_Total_Length);
                if(!channel_node->wait_receive_len) {
                    l2cap_packet = (l2cap_b_frame_packet_t *)channel_node->receive_data;

                    channel_node->receive_len = 0;
                    DBG_IPRINTF("l2cap_hci_events_handler: Handle=0x%x Channel_ID=0x%x Information_Payload=0x%x PDU_Length=0x%x\n"
                        , acl_packet->header.Handle, l2cap_packet->header.Channel_ID, l2cap_packet->Information_Payload, l2cap_packet->header.PDU_Length);
                    l2cap_call_channel_handler(channel_node, l2cap_packet->Information_Payload, l2cap_packet->header.PDU_Length);
                }
            }
            else {
                DBG_ASSERT(false);
            }

        }
        else {
            DBG_EPRINTF("l2cap_hci_events_handler: l2cap_channel_find(0x%x, 0x%x) fialed!!!\n", acl_packet->header.Handle, l2cap_packet->header.Channel_ID);
        }
    }
}

void l2cap_init(void)
{
    l2cap_context.hci_events_handler_node.handle = l2cap_hci_events_handler;
    hci_events_handler_register(&l2cap_context.hci_events_handler_node);
}