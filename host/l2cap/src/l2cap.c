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
#include "l2cap_signaling_packet.h"

#define MAX_NUM_L2CAP_CHANNEL_MANAGER  (2)
#define L2CAP_SIGNALING_CHANNEL_MTU  (48)

typedef struct l2cap_channel_manager_s {
    uint8_t is_valid;
    uint16_t Connection_Handle;
    uint16_t Channel_ID;
    uint8_t channel_receive_buffer[L2CAP_SIGNALING_CHANNEL_MTU];
    uint8_t channel_send_buffer[L2CAP_SIGNALING_CHANNEL_MTU];
    l2cap_channel_node_t signaling_channel;
} l2cap_channel_manager_t;

typedef struct l2cap_context_s {
    uint16_t acl_max_len;
    l2cap_channel_manager_t manager[MAX_NUM_L2CAP_CHANNEL_MANAGER];
    hci_events_handler_node_t hci_events_handler_node;
    l2cap_channel_node_t *receiving_channel;
    node_t *channel_list;
    node_t *events_handler_list;
} l2cap_context_t;
static l2cap_context_t l2cap_context = {0};

static l2cap_channel_manager_t *l2cap_free_channel_manager_get(void)
{
    uint8_t i = 0;

	for(; i < MAX_NUM_L2CAP_CHANNEL_MANAGER; i++) {
        if(!l2cap_context.manager[i].is_valid) {
            l2cap_context.manager[i].is_valid = true;
            return &l2cap_context.manager[i];
        }
    }
    
    DBG_EPRINTF("l2cap_free_channel_manager_get failed!!!\n");
    return NULL;
}

static l2cap_channel_manager_t *l2cap_channel_manager_find(uint16_t Connection_Handle, uint16_t Channel_ID)
{
    uint8_t i = 0;

    for(;i < MAX_NUM_L2CAP_CHANNEL_MANAGER; i++) {
        if((l2cap_context.manager[i].is_valid)
            && (l2cap_context.manager[i].Connection_Handle == Connection_Handle)
            && (l2cap_context.manager[i].Channel_ID == Channel_ID)) {
            return &l2cap_context.manager[i];
        }
    }
    return NULL;
}

static void l2cap_channel_manager_free(l2cap_channel_manager_t *manager)
{
    if(manager) {
        manager->is_valid = false;
    }
}

static void l2cap_call_events_handler(uint8_t event_id, void *param)
{
    node_t *node_tmp = l2cap_context.events_handler_list;
    hci_events_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (hci_events_handler_node_t *)node_tmp;
        handler_node->handle(event_id, param);
        node_tmp = node_tmp->next;
    }
}

uint8_t l2cap_events_handler_register(l2cap_events_handler_node_t *handler_node)
{
    if(!add_node_to_tail(&l2cap_context.events_handler_list, (node_t *)handler_node)) {
        DBG_WPRINTF("add_node_to_tail fialed!!!\n");
        return false;
    }
    return true;
}

uint8_t l2cap_events_handler_unregister(l2cap_events_handler_node_t *handler_node)
{
    if(!remove_node_form_list(&l2cap_context.events_handler_list, (node_t *)handler_node)) {
        DBG_WPRINTF("remove_node_form_list fialed!!!\n");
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

uint8_t l2cap_channel_unregister(l2cap_channel_node_t *node)
{
    if(!remove_node_form_list(&l2cap_context.channel_list, (node_t *)node)) {
        DBG_WPRINTF("remove_node_form_list fialed!!!\n");
        return false;
    }
    return true;
}

static l2cap_channel_node_t *l2cap_channel_find_by_local_cid(uint16_t Connection_Handle, uint16_t Local_Channel_ID)
{
    node_t *node_tmp = l2cap_context.channel_list;
    l2cap_channel_node_t *channel_node = NULL;

    while(node_tmp) {
        channel_node = (l2cap_channel_node_t *)node_tmp;
        if((channel_node->Connection_Handle == Connection_Handle) && (channel_node->Local_Channel_ID == Local_Channel_ID)) {
            return channel_node;
        }
        node_tmp = node_tmp->next;
    }
    DBG_WPRINTF("l2cap_channel_find_by_local_cid(0x%x, 0x%x) failed!!!\n", Connection_Handle, Local_Channel_ID);
    return NULL;
}

#if 0
static l2cap_channel_node_t *l2cap_channel_find_by_peer_cid(uint16_t Connection_Handle, uint16_t Peer_Channel_ID)
{
    node_t *node_tmp = l2cap_context.channel_list;
    l2cap_channel_node_t *channel_node = NULL;

    while(node_tmp) {
        channel_node = (l2cap_channel_node_t *)node_tmp;
        if((channel_node->Connection_Handle == Connection_Handle) && (channel_node->Peer_Channel_ID == Peer_Channel_ID)) {
            return channel_node;
        }
        node_tmp = node_tmp->next;
    }
    DBG_WPRINTF("l2cap_channel_find_by_peer_cid(0x%x, 0x%x) failed!!!", Connection_Handle, Peer_Channel_ID);
    return NULL;
}
#endif

static uint8_t l2cap_can_send_now(l2cap_channel_node_t *channel_node)
{
    if(channel_node->mode == L2CAP_MODE_BASIC_L2CAP) {
        return channel_node->wait_send_len ? false : true;
    }
    else if(channel_node->mode == L2CAP_MODE_ENHANCED_CREDIT_BASED_FLOW_CONTROL) {
        return ((!channel_node->wait_send_len) && channel_node->send_Credits) ? true : false;
    }
    return false;
}

// TODO
static void l2cap_try_to_call_next_can_sand_notification(l2cap_channel_node_t *channel_node)
{
    l2cap_can_send_notification_node_t *notification_node = NULL;

    notification_node = (l2cap_can_send_notification_node_t *)pop_node_form_head(&channel_node->can_send_notification_list);
    if(notification_node && l2cap_can_send_now(channel_node)) {
        port_async_call_func(notification_node->cb, notification_node->cb_param);
    }
}

static void l2cap_hci_acl_can_send_notification_cb(void *param)
{
    l2cap_channel_node_t *channel_node = param;
    hci_acl_packet_t *acl_packet = hci_acl_send_buffer_get();
    uint8_t *dst_data = NULL;
    uint16_t dst_data_len = 0;

    acl_packet->header.Handle = channel_node->Connection_Handle;
    acl_packet->header.BC = 0x00;
    if(channel_node->mode == L2CAP_MODE_BASIC_L2CAP) {
        if(channel_node->wait_send_len && (channel_node->wait_send_len == channel_node->send_len)) {
            l2cap_b_frame_packet_t *l2cap_b_frame_packet = (l2cap_b_frame_packet_t *)acl_packet->Data;

            // first acl packet of host to controller
            acl_packet->header.PB = 0x00;
            l2cap_b_frame_packet->header.Channel_ID = channel_node->Peer_Channel_ID;
            l2cap_b_frame_packet->header.PDU_Length = channel_node->send_len;
            dst_data = l2cap_b_frame_packet->Information_Payload;
            dst_data_len = l2cap_context.acl_max_len > channel_node->wait_send_len ? channel_node->wait_send_len : l2cap_context.acl_max_len;
            acl_packet->header.Data_Total_Length = dst_data_len + sizeof(l2cap_b_frame_packet->header);
        }
        else if(channel_node->wait_send_len && (channel_node->wait_send_len < channel_node->send_len)) {
            // continue acl packet of host to controller
            acl_packet->header.PB = 0x01;
            dst_data = acl_packet->Data;
            dst_data_len = l2cap_context.acl_max_len > channel_node->wait_send_len ? channel_node->wait_send_len : l2cap_context.acl_max_len;
            acl_packet->header.Data_Total_Length = dst_data_len;
        }

        if(dst_data_len) {
            memcpy(dst_data, channel_node->send_data + channel_node->send_len - channel_node->wait_send_len, dst_data_len);
            channel_node->wait_send_len -= dst_data_len;
            hci_acl_packet_send(acl_packet);
            if(channel_node->wait_send_len) {
                channel_node->hci_acl_notification_node.Connection_Handle = channel_node->Connection_Handle;
                channel_node->hci_acl_notification_node.cb = l2cap_hci_acl_can_send_notification_cb;
                channel_node->hci_acl_notification_node.param = channel_node;
                hci_acl_can_send_notification_add(&channel_node->hci_acl_notification_node, false);
            }
            else {
                // l2cap packet sent
                channel_node->wait_send_len = 0;
                // send next
                l2cap_try_to_call_next_can_sand_notification(channel_node);
            }
        }
        else {
            DBG_EPRINTF("An l2cap packet is incorrectly sent.\n");
        }
    }
    else if(channel_node->mode == L2CAP_MODE_ENHANCED_CREDIT_BASED_FLOW_CONTROL) {
        if(channel_node->wait_send_len && ((channel_node->wait_send_len == channel_node->send_len) 
            || ((channel_node->wait_send_len < channel_node->send_len) 
            && ((channel_node->send_len - channel_node->wait_send_len) == channel_node->num_pdu_sent * channel_node->MPS)))) {
            l2cap_k_frame_packet_t *l2cap_k_frame_packet = (l2cap_k_frame_packet_t *)acl_packet->Data;

            // first acl packet of host to controller
            acl_packet->header.PB = 0x00;
            l2cap_k_frame_packet->header.Channel_ID = channel_node->Peer_Channel_ID;
            l2cap_k_frame_packet->header.PDU_Length = (channel_node->wait_send_len > (channel_node->MPS - sizeof(l2cap_k_frame_packet->header))
                ? (channel_node->MPS - sizeof(l2cap_k_frame_packet->header)) : channel_node->wait_send_len) + sizeof(l2cap_k_frame_packet->header.L2CAP_SDU_Length);
            l2cap_k_frame_packet->header.L2CAP_SDU_Length = channel_node->send_len;
            dst_data = l2cap_k_frame_packet->Information_Payload;
            // Consider the acl_max_len and PDU_Length sizes
            dst_data_len = l2cap_context.acl_max_len > (l2cap_k_frame_packet->header.PDU_Length - sizeof(l2cap_k_frame_packet->header.L2CAP_SDU_Length))
                ? (l2cap_k_frame_packet->header.PDU_Length - sizeof(l2cap_k_frame_packet->header.L2CAP_SDU_Length)) : l2cap_context.acl_max_len;
            acl_packet->header.Data_Total_Length = dst_data_len + sizeof(l2cap_k_frame_packet->header);
        }
        else if(channel_node->wait_send_len && (channel_node->wait_send_len < channel_node->send_len)) {
            // continue acl packet of host to controller
            acl_packet->header.PB = 0x01;
            dst_data = acl_packet->Data;
            dst_data_len = l2cap_context.acl_max_len > channel_node->wait_send_len ? channel_node->wait_send_len : l2cap_context.acl_max_len;
            acl_packet->header.Data_Total_Length = dst_data_len;
        }

        if(dst_data_len) {
            memcpy(dst_data, channel_node->send_data + channel_node->send_len - channel_node->wait_send_len, dst_data_len);
            channel_node->wait_send_len -= dst_data_len;
            hci_acl_packet_send(acl_packet);
            if(channel_node->wait_send_len) {
                if((channel_node->send_len - channel_node->wait_send_len) == (channel_node->num_pdu_sent + 1) * channel_node->MPS) {
                    channel_node->num_pdu_sent++;
                    channel_node->send_Credits--;
                }
                if(channel_node->send_Credits) {
                    channel_node->hci_acl_notification_node.Connection_Handle = channel_node->Connection_Handle;
                    channel_node->hci_acl_notification_node.cb = l2cap_hci_acl_can_send_notification_cb;
                    channel_node->hci_acl_notification_node.param = channel_node;
                    hci_acl_can_send_notification_add(&channel_node->hci_acl_notification_node, false);
                }
            }
            else {
                channel_node->num_pdu_sent = 0;
                channel_node->send_Credits--;
                // l2cap packet sent
                channel_node->wait_send_len = 0;
                // send next
                l2cap_try_to_call_next_can_sand_notification(channel_node);
            }
        }
        else {
            DBG_EPRINTF("An l2cap packet is incorrectly sent.\n");
        }
    }
    else {
        DBG_WPRINTF("mode = 0x%x has not been implemented.\n", channel_node->mode);
    }
}

uint8_t *l2cap_send_buffer_get(uint16_t Connection_Handle, uint16_t Local_Channel_ID)
{
    l2cap_channel_node_t *channel_node = l2cap_channel_find_by_local_cid(Connection_Handle, Local_Channel_ID);

    return channel_node->send_data;
}

// todo
void l2cap_packet_send(uint16_t Connection_Handle, uint16_t Local_Channel_ID, uint8_t *data, uint16_t data_len)
{
    l2cap_channel_node_t *channel_node = l2cap_channel_find_by_local_cid(Connection_Handle, Local_Channel_ID);

    DBG_IPRINTF("Connection_Handle=0x%x Local_Channel_ID=0x%x data=0x%x 0x%x data_len=0x%x\n", Connection_Handle, Local_Channel_ID, data[0], data[1], data_len);
    if(l2cap_can_send_now(channel_node) && (channel_node->send_data == data) && (data_len <= channel_node->MTU)) {
        channel_node->send_len = data_len;
        channel_node->wait_send_len = data_len;
        channel_node->hci_acl_notification_node.Connection_Handle = Connection_Handle;
        channel_node->hci_acl_notification_node.cb = l2cap_hci_acl_can_send_notification_cb;
        channel_node->hci_acl_notification_node.param = channel_node;
        hci_acl_can_send_notification_add(&channel_node->hci_acl_notification_node, true);
    }
    else {
        DBG_EPRINTF("l2cap_packet_send failed!!!\n");
    }
}

static void l2cap_can_send_notification_add_async(l2cap_can_send_notification_node_t *notification_node)
{
    l2cap_channel_node_t *channel_node = l2cap_channel_find_by_local_cid(notification_node->Connection_Handle, notification_node->Local_Channel_ID);

    if(l2cap_can_send_now(channel_node)) {
        notification_node->cb(notification_node->cb_param);
        // No packet may be sent in the callback so try to send the next packet
        l2cap_try_to_call_next_can_sand_notification(channel_node);
    }
    else {
        if(!add_node_to_tail(&channel_node->can_send_notification_list, (node_t *)notification_node)) {
            DBG_WPRINTF("l2cap_can_send_notification_add: add_node_to_tail failed!!! cb=0x%x\n", notification_node->cb);
        }
    }
}

void l2cap_can_send_notification_add(l2cap_can_send_notification_node_t *notification_node)
{
    // Asynchronous call required
    port_async_call_func((void *)l2cap_can_send_notification_add_async, notification_node);
}

static void l2cap_signaling_channel_handle(uint16_t Connection_Handle, uint16_t Local_Channel_ID, uint8_t *channel_data, uint16_t data_len)
{
    l2cap_signaling_packet_t *signaling_packet = (l2cap_signaling_packet_t *)channel_data;

    if(signaling_packet->header.Code == L2CAP_INFORMATION_REQ_CODE) {

    }
    else if(signaling_packet->header.Code == L2CAP_FLOW_CONTROL_CREDIT_IND_CODE) {
        l2cap_channel_node_t *channel_node = l2cap_channel_find_by_local_cid(Connection_Handle, Local_Channel_ID);

        channel_node->send_Credits += signaling_packet->parameter.flow_control_credit_ind.Credits;
        if(channel_node->send_Credits && channel_node->wait_receive_len) {
            channel_node->hci_acl_notification_node.Connection_Handle = channel_node->Connection_Handle;
            channel_node->hci_acl_notification_node.cb = l2cap_hci_acl_can_send_notification_cb;
            channel_node->hci_acl_notification_node.param = channel_node;
            hci_acl_can_send_notification_add(&channel_node->hci_acl_notification_node, true);
        }
    }
    else {
        l2cap_evt_signaling_packet_received_param_t param;
        
        param.Connection_Handle = Connection_Handle;
        param.signaling_packet = signaling_packet;
        l2cap_call_events_handler(L2CAP_EVT_SIGNALING_PACKET_RECEIVED, &param);
    }
}

static void l2cap_call_channel_handle_sync(l2cap_channel_node_t *channel_node)
{
    channel_node->handle(channel_node->Connection_Handle, channel_node->Local_Channel_ID, channel_node->receive_data, channel_node->receive_len);
}

static void l2cap_hci_events_handler(uint16_t event_id, void *param)
{
    DBG_IPRINTF("l2cap_hci_events_handler: event_id=0x%x\n", event_id);
    if(event_id == HCI_EVT_OPENED) {
        l2cap_context.acl_max_len = hci_acl_max_len_get();
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        hci_event_packet_t *event_packet = param;

        if(event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
            l2cap_channel_manager_t * manager = l2cap_channel_manager_find(event_packet->Event_Parameter.HCI_Disconnection_Complete.Connection_Handle, L2CAP_CID_LE_SIGNALING_CHANNEL);

            if(manager) {
                l2cap_channel_manager_free(manager);
            }
        }
        else if((event_packet->header.Event_Code == HCI_META_EVENT_CODE)
            && (event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE)) {
            l2cap_channel_manager_t *manager = NULL;

            manager = l2cap_free_channel_manager_get();
            if(manager) {
                manager->Connection_Handle = event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Connection_Handle;
                manager->Channel_ID = L2CAP_SIGNALING_CHANNEL_MTU;
                manager->signaling_channel.Connection_Handle = event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Connection_Handle;
                manager->signaling_channel.Local_Channel_ID = L2CAP_CID_LE_SIGNALING_CHANNEL;
                manager->signaling_channel.Peer_Channel_ID = L2CAP_CID_LE_SIGNALING_CHANNEL;
                manager->signaling_channel.mode = L2CAP_MODE_BASIC_L2CAP;
                manager->signaling_channel.MTU = L2CAP_SIGNALING_CHANNEL_MTU;
                manager->signaling_channel.MPS = manager->signaling_channel.MTU;
                manager->signaling_channel.receive_data = manager->channel_receive_buffer;
                manager->signaling_channel.send_data = manager->channel_send_buffer;
                manager->signaling_channel.handle = l2cap_signaling_channel_handle;
                l2cap_channel_register(&manager->signaling_channel);
            }
        }
    }
    else if(event_id == HCI_EVT_ACL_PACKET_RECEIVED) {
        hci_acl_packet_t *acl_packet = (hci_acl_packet_t *)param;
        l2cap_b_frame_packet_t *l2cap_b_frame = (l2cap_b_frame_packet_t *)acl_packet->Data;
        l2cap_k_frame_packet_t *l2cap_k_frame = (l2cap_k_frame_packet_t *)acl_packet->Data;
        l2cap_channel_node_t *channel_node = NULL;
        uint8_t received_data_valid = false;
        uint8_t *src_data = NULL;
        uint16_t src_data_len = 0;

        if(!l2cap_context.receiving_channel) {
            channel_node = l2cap_channel_find_by_local_cid(acl_packet->header.Handle, l2cap_b_frame->header.Channel_ID);
            l2cap_context.receiving_channel = channel_node;
        }
        else {
            channel_node = l2cap_context.receiving_channel;
        }

        if(channel_node) {
            // Recombination
            DBG_IPRINTF("l2cap_hci_events_handler: Data_Total_Length=0x%x MTU=0x%x MPS=0x%x mode=0x%x wait_receive_len=0x%x\n"
                , acl_packet->header.Data_Total_Length, channel_node->MTU, channel_node->MPS, channel_node->mode, channel_node->wait_receive_len);
            if(channel_node->mode == L2CAP_MODE_BASIC_L2CAP) {

                if(!channel_node->wait_receive_len && (acl_packet->header.PB == 0x02)) {
                    // first acl packet of controller to host
                    channel_node->receive_len = l2cap_b_frame->header.PDU_Length;
                    channel_node->wait_receive_len = channel_node->receive_len;
                    src_data = l2cap_b_frame->Information_Payload;
                    src_data_len = acl_packet->header.Data_Total_Length - sizeof(l2cap_b_frame->header);
                    received_data_valid = true;
                }
                else if(channel_node->wait_receive_len && acl_packet->header.PB == 0x01) {
                    src_data = acl_packet->Data;
                    src_data_len = acl_packet->header.Data_Total_Length;
                    received_data_valid = true;
                }

                if(received_data_valid && (channel_node->wait_receive_len >= src_data_len)) {
                    memcpy(channel_node->receive_data + (channel_node->receive_len - channel_node->wait_receive_len), src_data, src_data_len);
                    channel_node->wait_receive_len -= src_data_len;
                    if(!channel_node->wait_receive_len) {
                        l2cap_context.receiving_channel = NULL;
                        port_async_call_func((void *)l2cap_call_channel_handle_sync, channel_node);
                    }
                }
                else {
                    DBG_EPRINTF("Packet is lost!!!\n");
                    channel_node->wait_receive_len = 0;
                }
            }
            else if(channel_node->mode == L2CAP_MODE_ENHANCED_CREDIT_BASED_FLOW_CONTROL) {
                if(!channel_node->wait_receive_len && channel_node->first_acl_received && (acl_packet->header.PB == 0x02)) {
                    channel_node->receive_len = l2cap_k_frame->header.L2CAP_SDU_Length;
                    channel_node->wait_receive_len = channel_node->receive_len;
                    src_data = l2cap_k_frame->Information_Payload;
                    src_data_len = acl_packet->header.Data_Total_Length - sizeof(l2cap_k_frame->header);
                    received_data_valid = true;
                }
                else if(channel_node->wait_receive_len && !channel_node->first_acl_received){
                    if(acl_packet->header.PB == 0x02) {
                        // first acl packet of controller to host
                        src_data = l2cap_b_frame->Information_Payload;
                        src_data_len = acl_packet->header.Data_Total_Length - sizeof(l2cap_b_frame->header);
                    }
                    else {
                        // continue
                        src_data = acl_packet->Data;
                        src_data_len = acl_packet->header.Data_Total_Length;
                    }
                    received_data_valid = true;
                }

                if(received_data_valid && (channel_node->wait_receive_len >= src_data_len)) {
                    memcpy(channel_node->receive_data + (channel_node->receive_len - channel_node->wait_receive_len), src_data, src_data_len);
                    channel_node->wait_receive_len -= src_data_len;
                    if(!channel_node->wait_receive_len) {
                        channel_node->first_acl_received = true;
                        l2cap_context.receiving_channel = NULL;
                        port_async_call_func((void *)l2cap_call_channel_handle_sync, channel_node);
                    }
                }
                else {
                    DBG_EPRINTF("Packet is lost!!!\n");
                    // TODO: disconnect
                }
            }

        }
        else {
            DBG_EPRINTF("l2cap_hci_events_handler: l2cap_channel_find(0x%x, 0x%x) fialed!!!\n", acl_packet->header.Handle, l2cap_b_frame->header.Channel_ID);
        }
    }
}

void l2cap_init(void)
{
    l2cap_context.hci_events_handler_node.handle = l2cap_hci_events_handler;
    hci_events_handler_register(&l2cap_context.hci_events_handler_node);
}