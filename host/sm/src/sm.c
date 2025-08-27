#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "sm_internal.h"

void sm_connection_resource_add(sm_connection_resource_t *resource, gap_handle_t gap_handle)
{
    memset(resource, 0, sizeof(sm_connection_resource_t));
    resource->gap_handle = gap_handle;
    resource->channel_handle = l2cap_fixed_channel_add(&resource->channel, gap_handle, L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL
        , SM_CHANNEL_MTU, &resource, sm_l2cap_channel_connected_cb, resource, sm_l2cap_channel_received_cb);
    add_node_to_tail(&sm_context.resource_list, (node_t *)resource);
}

#if 0
void sm_req(sm_req_t *req)
{
    uint8_t param_valid = true;
    sm_connection_resource_t *resource = NULL;

    // TODO: 检查参数
    resource = sm_connection_resource_get(req->param.gap_handle);
    if(!resource) {
        param_valid = false;
    }
    else {
        if(req->id == SM_REQ_START_SECURITY) {
            
        }
    }
    if(param_valid) {
        add_node_to_tail(&resource->req_list, (node_t *)req);
        sm_try_to_process_next_req(resource);
    }
    else {
        DBG_WPRINTF("Invalid parameter!!!\n");
    }
}
#endif

void sm_evt_handler_register(sm_evt_handler_node_t *handler_node)
{
    add_node_to_tail(&sm_context.evt_handler_list, (node_t *)handler_node);
}

void sm_evt_handler_unregister(sm_evt_handler_node_t *handler_node)
{
    remove_node_form_list(&sm_context.evt_handler_list, (node_t *)handler_node);
}

void sm_init(void)
{
    const struct uECC_Curve_t *curve = uECC_secp256r1();
    uint8_t d_inv[2] = {0};
    uint8_t r_inv[2] = {0};

    // IRK = d1(IR, 1, 0)
    d_inv[0] = 0x0;
    d_inv[1] = 0x1;
    r_inv[0] = 0x0;
    r_inv[1] = 0x0;
    bt_crypto_d1(SM_IR_Inv, d_inv, r_inv, SM_Local_IRK_Inv);
    uECC_compute_public_key(SM_Local_Private_Key_Inv, SM_Local_Public_Key_Inv, curve);

    memset(&sm_context, 0, sizeof(sm_context));
    sm_context.hci_evt_handler.handle = sm_hci_evt_handle;
    sm_context.hci_evt_handler.original_param = &sm_context;
    hci_evt_handler_register(&sm_context.hci_evt_handler);
    sm_context.gap_evt_handler.handle = sm_gap_evt_handle;
    sm_context.gap_evt_handler.original_param = &sm_context;
    gap_evt_handler_register(&sm_context.gap_evt_handler);
}