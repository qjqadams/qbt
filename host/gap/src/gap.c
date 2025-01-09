#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gap_internal.h"

static void gap_hci_evt_handle(hci_evt_id_t event_id, hci_evt_param_t *events_param, void *original_param)
{
    if(event_id == HCI_EVT_OPENED) {
        gap_context.state = GAP_STATE_OPENED;
        gap_call_events_handler(GAP_EVT_OPENED, NULL);
        gap_try_to_process_next_req();
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {

    }
}

gap_handle_t gap_peripheral_add(gap_peripheral_context_t *context)
{
    context->state = GAP_PERIPHERAL_STATE_UNINIT;
    add_node_to_tail(&gap_context.peripheral_list, (node_t *)context);
    return (gap_handle_t)context;
}

void gap_peripheral_init(gap_handle_t handle)
{
    gap_peripheral_context_t *context = NULL;

    context = gap_peripheral_context_get(handle);
    if(context) {
        context->Advertising_Handle = gap_advertising_handle_assignment();
        context->state = GAP_PERIPHERAL_STATE_IDLE; 
    }
}

void gap_req(gap_req_node_t *node)
{
    uint8_t param_valid = true;

    // TODO: 检查参数
    if(node->id == GAP_REQ_PERIPHERAL_MODES_ENTER) {
        gap_peripheral_context_t *context = gap_peripheral_context_get(node->param.peripheral_modes_enter.peripheral_handle);
        if(!context
            || (node->param.peripheral_modes_enter.peripheral_modes.discovery_mode == GAP_NON_DISCOVERABLE_MODE)
            || (node->param.peripheral_modes_enter.peripheral_modes.connection_mode == GAP_NON_CONNECTABLE_MODE)) {
            param_valid = false;
        }
    }
    else if(node->id == GAP_REQ_PERIPHERAL_MODES_EXIT) {
        gap_peripheral_context_t *context = gap_peripheral_context_get(node->param.peripheral_modes_enter.peripheral_handle);
        if(!context) {
            param_valid = false;
        }
    }
    if(param_valid) {
        add_node_to_tail(&gap_context.req_list, (node_t *)node);
        gap_try_to_process_next_req();
    }
    else {
        DBG_WPRINTF("Invalid parameter!!!\n");
    }
}

void gap_evt_handler_register(gap_evt_handler_node_t *handler_node)
{
    add_node_to_tail(&gap_context.evt_handler_list, (node_t *)handler_node);
}

void gap_events_handler_unregister(gap_evt_handler_node_t *handler_node)
{
    remove_node_form_list(&gap_context.evt_handler_list, (node_t *)handler_node);
}

void gap_init(void)
{
    gap_context.hci_evt_handler_node.original_param = &gap_context;
    gap_context.hci_evt_handler_node.handle = gap_hci_evt_handle;
    hci_evt_handler_register(&gap_context.hci_evt_handler_node);
}