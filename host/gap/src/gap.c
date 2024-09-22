#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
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

static void gap_hci_can_send_notification_cb(void *param)
{
    fsm_indication(param, GAP_IND_HCI_COMMAND_CAN_SEND_NOW, NULL);
}

static void gap_hci_events_handler(hci_event_id_t event_id, void *param, void *original_param)
{
    gap_context_t *context = original_param;

    DBG_IPRINTF("gap_hci_events_handler: event_id=%x\n", event_id);
    if(event_id == HCI_EVT_OPENED) {
        fsm_indication(&context->fsm, GAP_IND_HCI_EVT_OPENED, NULL);
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        context->ind_param.hci_event_packet_received.event_packet = param;
        fsm_indication(&context->fsm, GAP_IND_HCI_EVENT_PACKET_RECEIVED, &context->ind_param.hci_event_packet_received);
    }
}

static void gap_state_idle_ind_hci_evt_opened(gap_context_t *context, void *param)
{
    DBG_IPRINTF("gap_state_idle_ind_hci_evt_opened: context=0x%x\n", context);
    context->hci_cmd_notification_node.cb = gap_hci_can_send_notification_cb;
    context->hci_cmd_notification_node.param = &context->fsm;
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
                context->msg_in_process = NULL;
                gap_try_to_process_next_msg(context);
            }
        }
    }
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
    gap_context.msg_in_process = (void *)true;
}

void gap_try_to_process_next_msg(gap_context_t *context)
{
    gap_msg_node_t *msg = NULL;

    if(!context->msg_in_process) {
        msg = (gap_msg_node_t *)pop_node_form_head(&context->msg_list);
        if(msg) {
            if(msg->id == GAP_MSG_PERIPHERAL_MODES_ENTER) {
                uint8_t device_name_len = 0;
                gap_peripheral_context_t *peripheral_context = gap_peripheral_context_get(msg->param.peripheral_modes_enter.peripheral_handle);
                if(peripheral_context) {
                    context->msg_in_process = msg;
                    for(device_name_len = 0; device_name_len < GAP_DEVICE_NAME_MAX_SIZE; device_name_len++) {
                        if(!msg->param.peripheral_modes_enter.Device_Name[device_name_len]) {
                            break;
                        }
                    }
                    memcpy(peripheral_context->ind_param.modes_enter.Device_Name, msg->param.peripheral_modes_enter.Device_Name, device_name_len);
                    peripheral_context->ind_param.modes_enter.device_name_len = device_name_len;
                    memcpy(&peripheral_context->ind_param.modes_enter.peripheral_modes, &msg->param.peripheral_modes_enter.peripheral_modes, sizeof(peripheral_context->ind_param.modes_enter.peripheral_modes));
                    peripheral_context->ind_param.modes_enter.address_generation_mode = msg->param.peripheral_modes_enter.generation_mode;
                    if(msg->param.peripheral_modes_enter.generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
                        memcpy(peripheral_context->ind_param.modes_enter.random_address_to_use, msg->param.peripheral_modes_enter.random_address_to_use, sizeof(peripheral_context->ind_param.modes_enter.random_address_to_use));
                    }
                    fsm_indication(&peripheral_context->fsm, GAP_PERIPHERAL_IND_MODES_ENTER, &peripheral_context->ind_param.modes_enter);
                }
            }
            else if(msg->id == GAP_MSG_PERIPHERAL_MODES_EXIT) {
                gap_peripheral_context_t *peripheral_context = gap_peripheral_context_get(msg->param.peripheral_modes_enter.peripheral_handle);
                if(peripheral_context) {
                    context->msg_in_process = msg;
                    fsm_indication(&context->fsm, GAP_PERIPHERAL_IND_MODES_EXIT, NULL);
                }
            }
        }
    }
}

void gap_msg_process_finished(void **params)
{
    gap_context_t *context = params[0];

    context->msg_in_process->cb(gap_context.msg_in_process->cb_param, &context->msg_result);
    context->msg_in_process = NULL;
    gap_try_to_process_next_msg(context);
}

void gap_msg_push(gap_msg_node_t *msg)
{
    gap_context_t *context = &gap_context;

    DBG_IPRINTF("gap_msg_push id=0x%x\n", msg->id);
    add_node_to_tail(&context->msg_list, (node_t *)msg);
    gap_try_to_process_next_msg(context);
}