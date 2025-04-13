#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "att_internal.h"

void att_connection_resource_add(att_connection_resource_t *resource, gap_handle_t gap_handle)
{
    memset(resource, 0, sizeof(att_connection_resource_t));
    resource->gap_handle = gap_handle;
    resource->bearer.bearer_type = ATT_BEARER_UNENHANCED;
    resource->bearer.channel_handle = l2cap_fixed_channel_add(&resource->bearer.channel, gap_handle, L2CAP_CID_LE_ATTRIBUTE_PROTOCOL
        , ATT_CHANNEL_MTU, &resource->bearer, att_l2cap_channel_connected_cb, &resource->bearer, att_l2cap_channel_received_cb);
    resource->bearer.server_state = ATT_SERVER_CLOSED;
    resource->bearer.client_state = ATT_CLIENT_CLOSED;
    add_node_to_tail(&att_context.resource_list, (node_t *)resource);
}

void att_req(att_req_t *req)
{
    uint8_t param_valid = true;
    att_connection_resource_t *resource = NULL;
    att_bearer_t *bearer = NULL;

    // TODO: 检查参数
    resource = att_connection_resource_get(req->param.gap_handle);
    if(!resource) {
        param_valid = false;
    }
    else {
        // TODO: 若Enhanced Bearer已开启，则优先选择该方式。
        bearer = &resource->bearer;
        if(((req->id == ATT_REQ_HANDLE_VALUE_NTF) || (req->id == ATT_REQ_HANDLE_VALUE_IND))
            && (bearer->server_state == ATT_SERVER_CLOSED)) {
            param_valid = false;
        }
    }
    if(param_valid) {
        add_node_to_tail(&bearer->req_list, (node_t *)req);
        att_try_to_process_next_req(bearer);
    }
    else {
        DBG_WPRINTF("Invalid parameter!!!\n");
    }
}

void att_evt_handler_register(att_evt_handler_node_t *handler_node)
{
    add_node_to_tail(&att_context.evt_handler_list, (node_t *)handler_node);
}

void att_evt_handler_unregister(att_evt_handler_node_t *handler_node)
{
    remove_node_form_list(&att_context.evt_handler_list, (node_t *)handler_node);
}

void att_init(void)
{
    memset(&att_context, 0, sizeof(att_context));
    DBG_IPRINTF("att_init\n");
}