#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "att_internal.h"

att_bearer_handle_t att_bearer_add(att_bearer_node_t *bearer, gap_handle_t gap_handle)
{
    bearer->bearer_type = ATT_BEARER_UNENHANCED;
    bearer->channel_handle = l2cap_fixed_channel_add(&bearer->channel, gap_handle, L2CAP_CID_LE_ATTRIBUTE_PROTOCOL, ATT_CHANNEL_MTU, bearer, att_l2cap_channel_connected_cb, bearer, att_l2cap_channel_received_cb);
    bearer->server_state = ATT_SERVER_CLOSED;
    bearer->client_state = ATT_CLIENT_CLOSED;
    add_node_to_tail(&att_context.req_list, (node_t *)bearer);
    return (att_bearer_handle_t)bearer;
}

att_bearer_handle_t att_enhanced_bearer_add(att_bearer_node_t *bearer, gap_handle_t gap_handle)
{
    bearer->bearer_type = ATT_BEARER_ENHANCED;
    bearer->channel_handle = l2cap_channel_add(&bearer->channel, gap_handle, PSM_EATT, ATT_CHANNEL_MTU, bearer, att_l2cap_channel_connected_cb, bearer, att_l2cap_channel_received_cb);
    bearer->server_state = ATT_SERVER_CLOSED;
    bearer->client_state = ATT_CLIENT_CLOSED;
    add_node_to_tail(&att_context.req_list, (node_t *)bearer);
    return (att_bearer_handle_t)bearer;
}

void att_bearer_req(att_bearer_req_node_t *node)
{
    uint8_t param_valid = true;

    // TODO: 检查参数
    att_bearer_node_t *bearer = att_bearer_get(node->param.bearer_handle);
    if(!bearer) {
        param_valid = false;
    }
    if(((node->id == ATT_BEARER_REQ_HANDLE_VALUE_NTF) || (node->id == ATT_BEARER_REQ_HANDLE_VALUE_IND))
        && (bearer->server_state == ATT_SERVER_CLOSED)) {
        param_valid = false;
    }
    if(param_valid) {
        add_node_to_tail(&bearer->req_list, (node_t *)node);
        att_bearer_try_to_process_next_req(bearer);
    }
    else {
        DBG_WPRINTF("Invalid parameter!!!\n");
    }
}

void att_init(void)
{
    DBG_IPRINTF("att_init\n");
}