#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gap_common.h"
#include "gap_internal.h"

gap_context_t gap_context = {0};

static void gap_state_idle_ind_hci_evt_opened(gap_context_t *context, void *param);
static void gap_state_initializing_ind_hci_command_can_send_now(gap_context_t *context, void *param);
static void gap_state_initializing_ind_hci_event_packet_received(gap_context_t *context, gap_ind_hci_event_packet_received_param_t *gap_ind_param);

fsm_table_t gap_fsm_table[] = {
    {GAP_STATE_IDLE, GAP_IND_HCI_EVT_OPENED, (void *)gap_state_idle_ind_hci_evt_opened},
    {GAP_STATE_INITIALIZING, GAP_IND_HCI_COMMAND_CAN_SEND_NOW, (void *)gap_state_initializing_ind_hci_command_can_send_now},
    {GAP_STATE_INITIALIZING, GAP_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_state_initializing_ind_hci_event_packet_received},
};

void gap_call_events_handler(gap_event_id_t event_id, void *param)
{
    node_t *node_tmp = gap_context.events_handler_list;
    gap_events_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (gap_events_handler_node_t *)node_tmp;
        DBG_IPRINTF("gap_call_events_handler\n");
        handler_node->handle(event_id, param, handler_node->original_param);
        node_tmp = node_tmp->next;
    }
}

static void gap_async_fsm_indication_cb(void *param)
{
    gap_context_t *context = param;

    fsm_indication(&context->fsm, context->indication, &context->ind_param);
}

static void gap_hci_can_send_notification_cb(void *param)
{
    gap_context_t *context = param;

    context->indication = GAP_IND_HCI_COMMAND_CAN_SEND_NOW;
    port_async_call_func(gap_async_fsm_indication_cb, context);
}

static void gap_hci_events_handler(hci_event_id_t event_id, void *param, void *original_param)
{
    gap_context_t *context = original_param;

    DBG_IPRINTF("gap_hci_events_handler: event_id=%x\n", event_id);
    if(event_id == HCI_EVT_OPENED) {
        context->indication = GAP_IND_HCI_EVT_OPENED;
        port_async_call_func(gap_async_fsm_indication_cb, context);
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        context->indication = GAP_IND_HCI_EVENT_PACKET_RECEIVED;
        context->ind_param.hci_event_packet_received.event_packet = param;
        hci_receice_packet_retain();
        port_async_call_func(gap_async_fsm_indication_cb, context);
    }
}

static void gap_state_idle_ind_hci_evt_opened(gap_context_t *context, void *param)
{
    DBG_IPRINTF("gap_state_idle_ind_hci_evt_opened: context=0x%x\n", context);
    context->hci_cmd_notification_node.cb = gap_hci_can_send_notification_cb;
    context->hci_cmd_notification_node.param = context;
    hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
    context->state_context.initializing.sending_code = HCI_READ_BD_ADDR_OPCODE;  // todo
    fsm_state_change(&context->fsm, GAP_STATE_INITIALIZING);
}

static void gap_state_initializing_ind_hci_command_can_send_now(gap_context_t *context, void *param)
{
    hci_cmd_packet_t *cmd_packet = NULL;

    DBG_IPRINTF("gap_state_initializing_ind_hci_command_can_send_now: context=0x%x\n", context);
    if(context->state_context.initializing.sending_code == HCI_READ_BD_ADDR_OPCODE) {
        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_READ_BD_ADDR_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_Read_BD_ADDR_t);
        hci_cmd_packet_send(cmd_packet);
    }
    else {
        DBG_WPRINTF("sending_code = 0x%x is not implemented!!!\n", context->state_context.initializing.sending_code);
    }
}

static void gap_state_initializing_ind_hci_event_packet_received(gap_context_t *context, gap_ind_hci_event_packet_received_param_t *gap_ind_param)
{
    DBG_IPRINTF("gap_state_initializing_ind_hci_event_packet_received: context=0x%x\n", context);
    if(gap_ind_param->event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
        HCI_Command_Complete_t *HCI_Command_Complete =  &gap_ind_param->event_packet->Event_Parameter.HCI_Command_Complete;

        if(HCI_Command_Complete->Command_Opcode == HCI_READ_BD_ADDR_OPCODE) {
            if(!HCI_Command_Complete->Return_Parameters.HCI_Read_BD_ADDR_Return.Status) {
                memcpy(context->public_device_address, HCI_Command_Complete->Return_Parameters.HCI_Read_BD_ADDR_Return.BD_ADDR, sizeof(context->public_device_address));
                fsm_state_change(&context->fsm, GAP_STATE_OPENED);
                gap_call_events_handler(GAP_EVT_OPENED, NULL);
            }
        }
    }
    hci_receive_packet_release();
}

void gap_events_handler_register(gap_events_handler_node_t *handler_node)
{
    add_node_to_tail(&gap_context.events_handler_list, (node_t *)handler_node);
}

void gap_events_handler_unregister(gap_events_handler_node_t *handler_node)
{
    remove_node_form_list(&gap_context.events_handler_list, (node_t *)handler_node);
}

void gap_init(void)
{
    fsm_init(&gap_context.fsm, gap_fsm_table, sizeof(gap_fsm_table)/sizeof(gap_fsm_table[0]), GAP_STATE_IDLE, NULL, &gap_context);
    gap_context.hci_events_handler_node.original_param = &gap_context;
    gap_context.hci_events_handler_node.handle = gap_hci_events_handler;
    hci_events_handler_register(&gap_context.hci_events_handler_node);
}
