#ifndef _L2CAP_INTERNAL_H_
#define _L2CAP_INTERNAL_H_

#include "l2cap_common.h"

#define L2CAP_LE_SIGNALING_MTU (23)

typedef struct l2cap_context_s {
    uint16_t acl_max_len;
    uint8_t receive_buffer[L2CAP_RECEIVE_BUFFER_SIZE];
    uint16_t last_dynamic_cid;
    hci_evt_handler_node_t hci_evt_handler_node;
    gap_evt_handler_node_t gap_evt_handler_node;
    hci_acl_send_node_t hci_acl_send_node;
    l2cap_channel_node_t signaling_channel;
    node_t *channel_list;
    l2cap_channel_node_t *channel_in_receiving;
    node_t *req_list;
    l2cap_req_node_t *req_in_process;
    l2cap_req_result_t req_result;
    l2cap_req_context_t req_context;
} l2cap_context_t;
extern l2cap_context_t l2cap_context;

l2cap_channel_node_t *l2cap_channel_get(l2cap_channel_handle_t channel_handle);
l2cap_channel_node_t *l2cap_channel_get_by_gap_handle_cid(gap_handle_t gap_handle, uint16_t local_cid);
l2cap_channel_node_t *l2cap_channel_get_by_connection_handle_cid(uint16_t Connection_Handle, uint16_t local_cid);
uint16_t l2cap_dynamic_cid_alloc(gap_handle_t gap_handle);
void l2cap_req_completed(l2cap_req_result_t *result);
void l2cap_try_to_process_next_req(void);

#endif  // _L2CAP_INTERNAL_H_