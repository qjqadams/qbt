#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "l2cap_internal.h"

l2cap_context_t l2cap_context = {0};

static void l2cap_receive_state_idle_ind_hci_evt_opened(l2cap_context_t *context, void *l2cap_receive_ind_param);
static void l2cap_receive_state_open_ind_hci_acl_packet_received(l2cap_context_t *context, l2cap_receive_ind_hci_acl_packet_received_param_t *l2cap_receive_ind_param);
static void l2cap_receive_state_b_frame_receiving_ind_hci_acl_packet_received(l2cap_context_t *context, l2cap_receive_ind_hci_acl_packet_received_param_t *l2cap_receive_ind_param);

fsm_table_t l2cap_receive_fsm_table[] = {
    {L2CAP_RECEIVE_STATE_IDLE, L2CAP_RECEIVE_IND_HCI_EVT_OPENED, (void *)l2cap_receive_state_idle_ind_hci_evt_opened},
    {L2CAP_RECEIVE_STATE_OPEN, L2CAP_RECEIVE_IND_HCI_ACL_PACKET_RECEIVED, (void *)l2cap_receive_state_open_ind_hci_acl_packet_received},
    {L2CAP_RECEIVE_STATE_B_FRAME_RECEIVING, L2CAP_RECEIVE_IND_HCI_ACL_PACKET_RECEIVED, (void *)l2cap_receive_state_b_frame_receiving_ind_hci_acl_packet_received},
};

static void l2cap_send_state_idle_ind_hci_evt_opened(l2cap_context_t *context, void *l2cap_send_ind_param);
static void l2cap_send_state_open_ind_send(l2cap_context_t *context, l2cap_send_ind_send_param_t *l2cap_send_ind_param);
static void l2cap_send_state_b_frame_sending_ind_hci_acl_can_send_now(l2cap_context_t *context, l2cap_send_ind_hci_acl_can_send_now_param_t *l2cap_send_ind_param);

fsm_table_t l2cap_send_fsm_table[] = {
    {L2CAP_SEND_STATE_IDLE, L2CAP_SEND_IND_HCI_EVT_OPENED, (void *)l2cap_send_state_idle_ind_hci_evt_opened},
    {L2CAP_SEND_STATE_OPEN, L2CAP_SEND_IND_SEND, (void *)l2cap_send_state_open_ind_send},
    {L2CAP_SEND_STATE_B_FRAME_SENDING, L2CAP_SEND_IND_HCI_ACL_CAN_SEND_NOW, (void *)l2cap_send_state_b_frame_sending_ind_hci_acl_can_send_now},
};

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

// 遍历channel_list，发送某个channel的数据
static void l2cap_try_to_send_next(l2cap_context_t *context)
{
    l2cap_channel_node_t *channel_node = (l2cap_channel_node_t *)context->channel_list;

    while(channel_node) {
        if(channel_node->wait_send_len) {
            break;
        }
        channel_node = (l2cap_channel_node_t *)channel_node->next;
    }

    if(channel_node) {
        context->send_ind_param.send.channel_node = channel_node;
        fsm_indication(&l2cap_context.send_fsm, L2CAP_SEND_IND_SEND, &l2cap_context.send_ind_param.send);
    }
}

// static void l2cap_call_received_cb_sync(l2cap_channel_node_t *channel_node)
// {
//     channel_node->received_cb(channel_node->received_param, channel_node->receive_data, channel_node->receive_len);
// }

static void l2cap_hci_acl_can_send_notification_cb(void *param)
{
    l2cap_context.send_ind_param.hci_acl_can_send_now.channel_node = param;
    fsm_indication(&l2cap_context.send_fsm, L2CAP_SEND_IND_HCI_ACL_CAN_SEND_NOW, &l2cap_context.send_ind_param.hci_acl_can_send_now);
}

static void l2cap_receive_state_idle_ind_hci_evt_opened(l2cap_context_t *context, void *l2cap_receive_ind_param)
{
    DBG_IPRINTF("l2cap_receive_state_idle_ind_hci_evt_opened\n");
    fsm_state_change(&context->receive_fsm, L2CAP_RECEIVE_STATE_OPEN);
}

static void l2cap_receive_state_open_ind_hci_acl_packet_received(l2cap_context_t *context, l2cap_receive_ind_hci_acl_packet_received_param_t *l2cap_receive_ind_param)
{
    hci_acl_packet_t *acl_packet = l2cap_receive_ind_param->acl_packet;
    l2cap_b_frame_packet_t *l2cap_b_frame = (l2cap_b_frame_packet_t *)acl_packet->Data;
    l2cap_channel_node_t *channel_node = NULL;
    uint8_t *src_data = NULL;
    uint16_t src_data_len = 0;
    
    channel_node = l2cap_channel_find_by_local_cid(acl_packet->header.Handle, l2cap_b_frame->header.Channel_ID);
    DBG_IPRINTF("l2cap_receive_state_open_ind_hci_acl_packet_received: channel_node=0x%x wait_receive_len=0x%x PB=0x%x\n", channel_node, channel_node->wait_receive_len, acl_packet->header.PB);
    if(channel_node && !channel_node->wait_receive_len && (acl_packet->header.PB == 0x02)) {
        // first acl packet of controller to host
        if(channel_node->mode == L2CAP_MODE_BASIC_L2CAP) {
            fsm_state_change(&context->receive_fsm, L2CAP_RECEIVE_STATE_B_FRAME_RECEIVING);
            channel_node->receive_len = l2cap_b_frame->header.PDU_Length;
            channel_node->wait_receive_len = channel_node->receive_len;
            src_data = l2cap_b_frame->Information_Payload;
            src_data_len = acl_packet->header.Data_Total_Length - sizeof(l2cap_b_frame->header);
            if(channel_node->wait_receive_len >= src_data_len) {
                memcpy(channel_node->receive_data + (channel_node->receive_len - channel_node->wait_receive_len), src_data, src_data_len);
                channel_node->wait_receive_len -= src_data_len;
                if(!channel_node->wait_receive_len) {
                    fsm_state_change(&context->receive_fsm, L2CAP_RECEIVE_STATE_OPEN);
                    if(channel_node->received_cb) {
                        channel_node->received_cb(channel_node->received_param, channel_node->receive_data, channel_node->receive_len);
                    }
                }
                else {
                    // 等待接收下一包
                    context->receive_state_context.b_frame_receiving.channel_node = channel_node;
                }
            }
            else {
                DBG_EPRINTF("l2cap pdu receive error!!! wait_receive_len=0x%x src_data_len=0x%x PB=0x%x.\n", channel_node->wait_receive_len, src_data_len);
            }
        }
        else {
            DBG_EPRINTF("mode=0x%x is not implement.\n");
        }
    }
    else {
        DBG_EPRINTF("l2cap pdu receive error!!! channel_node=0x%x wait_receive_len=0x%x PB=0x%x.\n", channel_node, channel_node->wait_receive_len, acl_packet->header.PB);
    }
}

static void l2cap_receive_state_b_frame_receiving_ind_hci_acl_packet_received(l2cap_context_t *context, l2cap_receive_ind_hci_acl_packet_received_param_t *l2cap_receive_ind_param)
{
    hci_acl_packet_t *acl_packet = l2cap_receive_ind_param->acl_packet;
    l2cap_channel_node_t *channel_node = context->receive_state_context.b_frame_receiving.channel_node;
    uint8_t *src_data = NULL;
    uint16_t src_data_len = 0;
    
    DBG_IPRINTF("l2cap_receive_state_b_frame_receiving_ind_hci_acl_packet_received: wait_receive_len=0x%x PB=0x%x\n", channel_node->wait_receive_len, acl_packet->header.PB);
    if(channel_node->wait_receive_len && (acl_packet->header.PB == 0x01)) {
        src_data = acl_packet->Data;
        src_data_len = acl_packet->header.Data_Total_Length;
        if(channel_node->wait_receive_len >= src_data_len) {
            memcpy(channel_node->receive_data + (channel_node->receive_len - channel_node->wait_receive_len), src_data, src_data_len);
            if(!channel_node->wait_receive_len) {
                fsm_state_change(&context->receive_fsm, L2CAP_RECEIVE_STATE_OPEN);
                channel_node->received_cb(channel_node->received_param, channel_node->receive_data, channel_node->receive_len);
            }
        }
        else {
            DBG_EPRINTF("l2cap pdu receive error!!! wait_receive_len=0x%x src_data_len=0x%x PB=0x%x.\n", channel_node->wait_receive_len, src_data_len);
        }
    }
    else {
        DBG_EPRINTF("l2cap pdu receive error!!! channel_node=0x%x wait_receive_len=0x%x PB=0x%x.\n", channel_node, channel_node->wait_receive_len, acl_packet->header.PB);
    }
}

static void l2cap_send_state_idle_ind_hci_evt_opened(l2cap_context_t *context, void *l2cap_send_ind_param)
{
    DBG_IPRINTF("l2cap_send_state_idle_ind_hci_evt_opened\n");
    fsm_state_change(&context->send_fsm, L2CAP_SEND_STATE_OPEN);
}

static void l2cap_send_state_open_ind_send(l2cap_context_t *context, l2cap_send_ind_send_param_t *l2cap_send_ind_param)
{
    l2cap_channel_node_t *channel_node = l2cap_send_ind_param->channel_node;

    DBG_IPRINTF("l2cap_send_state_open_ind_send: mode=0x%x\n", channel_node->mode);
    if(channel_node->mode == L2CAP_MODE_BASIC_L2CAP) {
        fsm_state_change(&context->send_fsm, L2CAP_SEND_STATE_B_FRAME_SENDING);
    }
    else {
        DBG_EPRINTF("mode=0x%x is not implement.\n", channel_node->mode);
    }
    context->hci_acl_notification_node.Connection_Handle = channel_node->Connection_Handle;
    context->hci_acl_notification_node.cb = l2cap_hci_acl_can_send_notification_cb;
    context->hci_acl_notification_node.param = channel_node;
    hci_acl_can_send_notification_add(&context->hci_acl_notification_node, true);
}

static void l2cap_send_state_b_frame_sending_ind_hci_acl_can_send_now(l2cap_context_t *context, l2cap_send_ind_hci_acl_can_send_now_param_t *l2cap_send_ind_param)
{
    l2cap_channel_node_t *channel_node = l2cap_send_ind_param->channel_node;
    hci_acl_packet_t *acl_packet = hci_acl_send_buffer_get();
    uint8_t *dst_data = NULL;
    uint16_t dst_data_len = 0;

    DBG_IPRINTF("l2cap_send_state_b_frame_sending_ind_hci_acl_can_send_now: wait_send_len=0x%x send_len=0x%x\n", channel_node->wait_send_len, channel_node->send_len);
    acl_packet->header.Handle = channel_node->Connection_Handle;
    acl_packet->header.BC = 0x00;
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
            context->hci_acl_notification_node.Connection_Handle = channel_node->Connection_Handle;
            context->hci_acl_notification_node.cb = l2cap_hci_acl_can_send_notification_cb;
            context->hci_acl_notification_node.param = channel_node;
            hci_acl_can_send_notification_add(&context->hci_acl_notification_node, false);
        }
        else {
            // l2cap packet sent
            fsm_state_change(&context->send_fsm, L2CAP_SEND_STATE_OPEN);
            if(channel_node->sent_cb) {
                channel_node->sent_cb(channel_node->sent_param);
            }
            // send next
            l2cap_try_to_send_next(context);
        }
    }
    else {
        DBG_EPRINTF("l2cap send error.\n");
    }
}

static void l2cap_hci_events_handler(hci_event_id_t event_id, void *param, void *original_param)
{
    l2cap_context_t *context = original_param;

    DBG_IPRINTF("l2cap_hci_events_handler: event_id=0x%x.\n", event_id);
    if(event_id == HCI_EVT_OPENED) {
        hci_evt_opened_param_t *hci_event_param = param;
        context->acl_max_len = hci_event_param->acl_max_len;
        fsm_indication(&context->receive_fsm, L2CAP_RECEIVE_IND_HCI_EVT_OPENED, NULL);
        fsm_indication(&context->send_fsm, L2CAP_SEND_IND_HCI_EVT_OPENED, NULL);
    }
    else if(event_id == HCI_EVT_ACL_PACKET_RECEIVED) {
        context->receive_ind_param.hci_acl_packet_received.acl_packet = param;
        fsm_indication(&context->receive_fsm, L2CAP_RECEIVE_IND_HCI_ACL_PACKET_RECEIVED, &l2cap_context.receive_ind_param.hci_acl_packet_received);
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

void l2cap_packet_send(l2cap_channel_node_t *channel_node, uint8_t *Information_Payload, uint16_t PDU_Length)
{
    if(!channel_node->wait_send_len && (PDU_Length <= channel_node->MTU)) {
        channel_node->send_data = Information_Payload;
        channel_node->wait_send_len = PDU_Length;
        channel_node->send_len = PDU_Length;
        l2cap_try_to_send_next(&l2cap_context);
    }
    else {
        DBG_EPRINTF("wait_send_len=0x%x PDU_Length=0x%x MTU=0x%x!!!\n", channel_node->wait_send_len, PDU_Length, channel_node->MTU);
    }
}

void l2cap_init(void)
{
    fsm_init(&l2cap_context.receive_fsm, l2cap_receive_fsm_table, sizeof(l2cap_receive_fsm_table)/sizeof(l2cap_receive_fsm_table[0]), L2CAP_RECEIVE_STATE_IDLE, NULL, &l2cap_context);
    fsm_init(&l2cap_context.send_fsm, l2cap_send_fsm_table, sizeof(l2cap_send_fsm_table)/sizeof(l2cap_send_fsm_table[0]), L2CAP_SEND_STATE_IDLE, NULL, &l2cap_context);
    l2cap_context.hci_events_handler_node.handle = l2cap_hci_events_handler;
    l2cap_context.hci_events_handler_node.original_param = &l2cap_context;
    hci_events_handler_register(&l2cap_context.hci_events_handler_node);
}