#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "l2cap_internal.h"

static void l2cap_hci_evt_handle(hci_evt_id_t evt_id, hci_evt_param_t *evt_param, void *original_param)
{
    if(evt_id == HCI_EVT_OPENED) {
        l2cap_context.acl_max_len = evt_param->opened.acl_max_len;
    }
    else if(evt_id == HCI_EVT_ACL_PACKET_RECEIVED) {
        l2cap_channel_node_t *channel = NULL;
        uint8_t *src_data = NULL;
        uint16_t src_data_len = 0;
        if(evt_param->acl_packet_received.header.PB == 0x02) {
            l2cap_frame_packet_t *packet = NULL;
            packet = (l2cap_frame_packet_t *)evt_param->acl_packet_received.Data;
            // TODO:single channel
            channel = l2cap_channel_get_by_connection_handle_cid(evt_param->acl_packet_received.header.Handle, packet->b.header.Channel_ID);
            if(channel && !channel->wait_receive_len) {
                channel->receive_len = packet->b.header.PDU_Length;
                channel->wait_receive_len = channel->receive_len;
                src_data = packet->b.Information_Payload;
                src_data_len = evt_param->acl_packet_received.header.Data_Total_Length - sizeof(packet->b.header);
                if(channel->wait_receive_len >= src_data_len) {
                    memcpy(l2cap_context.receive_buffer + (channel->receive_len - channel->wait_receive_len), src_data, src_data_len);
                    channel->wait_receive_len -= src_data_len;
                    if(!channel->wait_receive_len) {
                        channel->received_cb(channel->received_param, l2cap_context.receive_buffer, channel->receive_len);
                    }
                    else {
                        // 还需收continue packet所以记住channel
                        l2cap_context.channel_in_receiving = channel;
                    }
                }
                else {
                    DBG_EPRINTF("l2cap pdu receive error!!! wait_receive_len=0x%x src_data_len=0x%x PB=0x%x.\n", channel->wait_receive_len, src_data_len);
                }
            }
            else {
                DBG_EPRINTF("l2cap pdu receive error!!! channel=0x%x wait_receive_len=0x%x PB=0x%x.\n", channel, channel->wait_receive_len, evt_param->acl_packet_received.header.PB);
            }
        }
        else if(evt_param->acl_packet_received.header.PB == 0x01) {
            channel = l2cap_context.channel_in_receiving;
            if(channel->wait_receive_len && (evt_param->acl_packet_received.header.PB == 0x01)) {
                src_data = evt_param->acl_packet_received.Data;
                src_data_len = evt_param->acl_packet_received.header.Data_Total_Length;
                if(channel->wait_receive_len >= src_data_len) {
                    memcpy(l2cap_context.receive_buffer + (channel->receive_len - channel->wait_receive_len), src_data, src_data_len);
                    if(!channel->wait_receive_len) {
                        channel->received_cb(channel->received_param, l2cap_context.receive_buffer, channel->receive_len);
                    }
                }
                else {
                    DBG_EPRINTF("l2cap pdu receive error!!! wait_receive_len=0x%x src_data_len=0x%x PB=0x%x.\n", channel->wait_receive_len, src_data_len);
                }
            }
            else {
                DBG_EPRINTF("l2cap pdu receive error!!! channel=0x%x wait_receive_len=0x%x PB=0x%x.\n", channel, channel->wait_receive_len, evt_param->acl_packet_received.header.PB);
            }
        }
    }
}

static void l2cap_gap_evt_handle(gap_evt_id_t evt_id, gap_evt_param_t *evt_param, void *original_param)
{
    if(evt_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        l2cap_channel_node_t *channel = (l2cap_channel_node_t *)l2cap_context.channel_list;
        while(channel) {
            if(channel->gap_handle == evt_param->peripheral_connected.peripheral_handle) {
                channel->Connection_Handle = evt_param->peripheral_connected.Connection_Handle;
                if((channel->Local_Channel_ID == L2CAP_CID_LE_ATTRIBUTE_PROTOCOL) || (channel->Local_Channel_ID == L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL)) {
                    channel->state = L2CAP_CHANNEL_STATE_OPENED;
                    channel->connected_cb(channel->received_param, channel->Send_MTU, channel->Receive_MTU);
                }
            }
            channel = (l2cap_channel_node_t *)channel->next;
        }
    }
}

l2cap_channel_handle_t l2cap_channel_add(l2cap_channel_node_t *node, gap_handle_t gap_handle)
{
    if(!l2cap_channel_get_by_gap_handle_cid(gap_handle, node->Local_Channel_ID)) {
        if(node->Local_Channel_ID == L2CAP_CID_LE_ATTRIBUTE_PROTOCOL) {
            node->Peer_Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
            node->Receive_MTU = L2CAP_RECEIVE_BUFFER_SIZE;
        }
        else if(node->Local_Channel_ID == L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL) {
            node->Peer_Channel_ID = L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL;
            node->Receive_MTU = L2CAP_RECEIVE_BUFFER_SIZE;
        }
        node->state = L2CAP_CHANNEL_STATE_DISCONNECTED;
        add_node_to_tail(&l2cap_context.channel_list, (node_t *)node);
        return (l2cap_channel_handle_t)node;
    }
    else {
        DBG_WPRINTF("channel existed!!! gap_handle=0x%x cid=0x%x\n", gap_handle, L2CAP_CID_LE_ATTRIBUTE_PROTOCOL);
    }

    return NULL;
}

void l2cap_req(l2cap_req_node_t *node)
{
    uint8_t param_valid = true;

    // TODO: 检查参数
    if(node->id == L2CAP_REQ_SEND) {
        l2cap_channel_node_t *channel = l2cap_channel_get(node->param.send.channel_handle);
        if(!channel || !node->param.send.data || !node->param.send.len) {
            param_valid = false;
        }
    }
    if(param_valid) {
        add_node_to_tail(&l2cap_context.req_list, (node_t *)node);
        l2cap_try_to_process_next_req();
    }
    else {
        DBG_WPRINTF("Invalid parameter!!!\n");
    }
}

void l2cap_init(void)
{
    l2cap_context.hci_evt_handler_node.handle = l2cap_hci_evt_handle;
    l2cap_context.hci_evt_handler_node.original_param = &l2cap_context;
    hci_evt_handler_register(&l2cap_context.hci_evt_handler_node);
    l2cap_context.gap_evt_handler_node.handle = l2cap_gap_evt_handle;
    l2cap_context.gap_evt_handler_node.original_param = &l2cap_context;
    gap_evt_handler_register(&l2cap_context.gap_evt_handler_node);
    // TODO: signaling channel init
}