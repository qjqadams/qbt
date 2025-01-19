#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "l2cap_internal.h"

l2cap_context_t l2cap_context = {0};

// =====================================================
// channel相关函数
// =====================================================
l2cap_channel_node_t *l2cap_channel_get(l2cap_channel_handle_t channel_handle)
{
    l2cap_channel_node_t *channel = (l2cap_channel_node_t *)l2cap_context.channel_list;

    while(channel) {
        if((l2cap_channel_handle_t)channel == channel_handle) {
            return channel;
        }
        channel = (l2cap_channel_node_t *)channel->next;
    }
    DBG_WPRINTF("l2cap_channel_get(0x%x) failed!!!\n", channel_handle);
    return NULL;
}

l2cap_channel_node_t *l2cap_channel_get_by_gap_handle_cid(gap_handle_t gap_handle, uint16_t local_cid)
{
    l2cap_channel_node_t *channel = (l2cap_channel_node_t *)l2cap_context.channel_list;

    while(channel) {
        if((channel->gap_handle == gap_handle) && (channel->Local_Channel_ID == local_cid)) {
            return channel;
        }
        channel = (l2cap_channel_node_t *)channel->next;
    }
    DBG_WPRINTF("l2cap_channel_get_by_gap_handle_cid(0x%x,0x%x) failed!!!\n", gap_handle, local_cid);
    return NULL;
}

l2cap_channel_node_t *l2cap_channel_get_by_connection_handle_cid(uint16_t Connection_Handle, uint16_t local_cid)
{
    l2cap_channel_node_t *channel = (l2cap_channel_node_t *)l2cap_context.channel_list;

    while(channel) {
        if((channel->Connection_Handle == Connection_Handle) && (channel->Local_Channel_ID == local_cid)) {
            return channel;
        }
        channel = (l2cap_channel_node_t *)channel->next;
    }
    DBG_WPRINTF("l2cap_channel_get_by_connection_handle_cid(0x%x,0x%x) failed!!!\n", Connection_Handle, local_cid);
    return NULL;
}


// =====================================================
// req相关函数
// =====================================================
void l2cap_req_completed(l2cap_req_result_t *result)
{
    l2cap_req_node_t *req_in_process = l2cap_context.req_in_process;

    remove_node_form_list(&l2cap_context.req_list, (node_t *)l2cap_context.req_in_process);
    l2cap_context.req_in_process = NULL;
    if(req_in_process->cb) {
        req_in_process->cb(req_in_process->original_param, result);
    }
    l2cap_try_to_process_next_req();
}

static void l2cap_hci_acl_sent_cb(void *original_param)
{
    l2cap_channel_node_t *channel = original_param;

    if(channel->wait_send_len) {
        uint16_t dst_data_len = 0;
        l2cap_context.hci_acl_send_node.header.Handle = channel->Connection_Handle;
        l2cap_context.hci_acl_send_node.header.BC = 0x00;
        l2cap_context.hci_acl_send_node.header.PB = 0x01;
        dst_data_len = l2cap_context.acl_max_len > channel->wait_send_len ? channel->wait_send_len : l2cap_context.acl_max_len;
        l2cap_context.hci_acl_send_node.header.Data_Total_Length = dst_data_len;
        l2cap_context.hci_acl_send_node.Data0 = channel->send_data + channel->send_len - channel->wait_send_len;
        l2cap_context.hci_acl_send_node.Data0_Len = dst_data_len;
        channel->wait_send_len -= dst_data_len;
        l2cap_context.hci_acl_send_node.Data1 = NULL;
        l2cap_context.hci_acl_send_node.Data1_Len = 0;
        hci_acl_send_req(&l2cap_context.hci_acl_send_node);
    }
    else {
        l2cap_context.req_result.id = L2CAP_REQ_SEND;
        l2cap_context.req_result.status = L2CAP_REQ_STATUS_SUCCEEDED;
        l2cap_context.req_result.param.channel_handle = (l2cap_channel_handle_t)channel;
        l2cap_req_completed(&l2cap_context.req_result);
    }
}

void l2cap_try_to_process_next_req(void)
{
    l2cap_req_node_t *node = NULL;
    uint8_t req_valid = false;

    if(!l2cap_context.req_in_process) {
        node = (l2cap_req_node_t *)l2cap_context.req_list;
        while(node && !req_valid) {
            l2cap_context.req_in_process = node;
            if(node->id == L2CAP_REQ_SEND) {
                l2cap_channel_node_t *channel = l2cap_channel_get(node->param.send.channel_handle);
                if(channel->state == L2CAP_CHANNEL_STATE_OPENED) {
                    req_valid = true;  // 请求有效退出while
                    uint16_t dst_data_len = 0;
                    if(channel->mode == L2CAP_MODE_BASIC_L2CAP) {
                        channel->send_data = node->param.send.data;
                        channel->wait_send_len = node->param.send.len;
                        channel->send_len = node->param.send.len;
                        DBG_IPRINTF("L2CAP_REQ_SEND first: send_data=0x%x wait_send_len=0x%x send_len=0x%x\n", channel->send_data, channel->wait_send_len, channel->send_len);
                        // 发送第一包
                        l2cap_context.hci_acl_send_node.original_param = (void *)channel;
                        l2cap_context.hci_acl_send_node.cb = l2cap_hci_acl_sent_cb;
                        l2cap_context.hci_acl_send_node.header.Handle = channel->Connection_Handle;
                        l2cap_context.hci_acl_send_node.header.BC = 0x00;
                        l2cap_context.hci_acl_send_node.header.PB = 0x00;
                        l2cap_context.req_context.b_frame_header.Channel_ID = channel->Peer_Channel_ID;
                        l2cap_context.req_context.b_frame_header.PDU_Length = channel->send_len;
                        // l2cap的第一个acl包需要放在b_frame_header
                        l2cap_context.hci_acl_send_node.Data0 = (uint8_t *)&l2cap_context.req_context.b_frame_header;
                        l2cap_context.hci_acl_send_node.Data0_Len = sizeof(l2cap_b_frame_header_t);
                        l2cap_context.hci_acl_send_node.header.Data_Total_Length = sizeof(l2cap_b_frame_header_t);
                        // 放置上层数据
                        dst_data_len = (l2cap_context.acl_max_len - sizeof(l2cap_b_frame_header_t)) > channel->wait_send_len ? channel->wait_send_len : (l2cap_context.acl_max_len - sizeof(l2cap_b_frame_header_t));
                        l2cap_context.hci_acl_send_node.Data1 = channel->send_data + channel->send_len - channel->wait_send_len;
                        l2cap_context.hci_acl_send_node.Data1_Len = dst_data_len;
                        channel->wait_send_len -= dst_data_len;
                        l2cap_context.hci_acl_send_node.header.Data_Total_Length = dst_data_len;
                        hci_acl_send_req(&l2cap_context.hci_acl_send_node);
                    }
                    else {
                        DBG_EPRINTF("mode=0x%x is not implement.\n", channel->mode);
                    }
                }
                else {
                    l2cap_context.req_result.id = L2CAP_REQ_SEND;
                    l2cap_context.req_result.status = L2CAP_REQ_STATUS_REQ_INVALID;
                    l2cap_context.req_result.param.channel_handle = (l2cap_channel_handle_t)channel;
                    remove_node_form_list(&l2cap_context.req_list, (node_t *)node);
                    l2cap_context.req_in_process = NULL;
                    if(node->cb) {
                        node->cb(node->original_param, &l2cap_context.req_result);
                    }
                }
            }
            node = (l2cap_req_node_t *)node->next;
        }
    }
}