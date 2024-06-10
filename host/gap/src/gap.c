#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gap_common.h"
#include "hci_ui.h"
#include "gatt_ui.h"
#include "fsm_ui.h"

#define MAX_NUM_GAP_ROLE  (2)
#define GAP_ROLE_MAX_NUM  (4)

typedef enum gap_peripheral_state_s {
    GAP_PERIPHERAL_STATE_IDLE,
    GAP_PERIPHERAL_STATE_MODES_ENTERING,
    GAP_PERIPHERAL_STATE_MODES_ENTERED,
    GAP_PERIPHERAL_STATE_MODES_EXITING,
    GAP_PERIPHERAL_STATE_CONNECTED,
} gap_peripheral_state_t;

typedef enum gap_peripheral_indication_e {
    GAP_PERIPHERAL_IND_MODES_ENTER,
    GAP_PERIPHERAL_IND_MODES_EXIT,
    GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW,
    GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED,
} gap_peripheral_indication_t;

typedef struct gap_peripheral_ind_modes_enter_param_s {
    uint8_t Device_Name[GAP_DEVICE_NAME_MAX_SIZE];
    uint8_t device_name_len;
    gap_address_generation_mode_t address_generation_mode;
    uint8_t random_address_to_use[6];
    gap_peripheral_modes_t peripheral_modes;
} gap_peripheral_ind_modes_enter_param_t;

// gap_peripheral_ind_modes_exit_param_t
// gap_peripheral_ind_hci_command_can_send_now_param_t

typedef struct gap_peripheral_ind_hci_event_packet_received_param_s {
    hci_event_packet_t *event_packet;
} gap_peripheral_ind_hci_event_packet_received_param_t;

static void gap_peripheral_state_idle_ind_modes_enter(gap_peripheral_context_t *context, gap_peripheral_ind_modes_enter_param_t *gap_peripheral_ind_param);
static void gap_peripheral_state_modes_entering_ind_hci_command_can_send_now(gap_peripheral_context_t *context, void *gap_peripheral_ind_param);
static void gap_peripheral_state_modes_entered_ind_modes_exit(gap_peripheral_context_t *context, void *param);
static void gap_peripheral_state_modes_entered_ind_hci_event_packet_received(gap_peripheral_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param);
static void gap_peripheral_state_modes_exiting_ind_hci_command_can_send_now(gap_peripheral_context_t *context, void *gap_peripheral_ind_param);
static void gap_peripheral_state_connected_ind_hci_event_packet_received(gap_peripheral_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param);

fsm_table_t gap_peripheral_fsm_table[] = {
    {GAP_PERIPHERAL_STATE_IDLE, GAP_PERIPHERAL_IND_MODES_ENTER, (void *)gap_peripheral_state_idle_ind_modes_enter},
    {GAP_PERIPHERAL_STATE_MODES_ENTERING, GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW, (void *)gap_peripheral_state_modes_entering_ind_hci_command_can_send_now},
    {GAP_PERIPHERAL_STATE_MODES_ENTERED, GAP_PERIPHERAL_IND_MODES_EXIT, (void *)gap_peripheral_state_modes_entered_ind_modes_exit},
    {GAP_PERIPHERAL_STATE_MODES_ENTERED, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_peripheral_state_modes_entered_ind_hci_event_packet_received},
    {GAP_PERIPHERAL_STATE_MODES_EXITING, GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW, (void *)gap_peripheral_state_modes_exiting_ind_hci_command_can_send_now},
    {GAP_PERIPHERAL_STATE_CONNECTED, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_peripheral_state_connected_ind_hci_event_packet_received},
    // {GAP_PERIPHERAL_STATE_CONNECTED, GAP_PERIPHERAL_IND_TERMINATE_CONNECTION, (void *)gap_peripheral_state_connected_ind_terminate_connection},
};

typedef enum gap_state_s {
    GAP_STATE_IDLE,
    GAP_STATE_INITIALIZING,
    GAP_STATE_OPENED,
    // GAP_STATE_PERIPHERAL_ONGOING,
} gap_state_t;

// gap_state_idle_context_t

typedef struct gap_state_initializing_context_s {
    hci_cmd_code_t sending_code;
} gap_state_initializing_context_t;

// gap_state_open_context_t
// gap_state_peripheral_ongoing_context_t

typedef union gap_state_context_u {
    gap_state_initializing_context_t initializing;
} gap_state_context_t;

typedef struct gap_context_s {
    uint8_t public_device_address[6];
    void *role_context[GAP_ROLE_MAX_NUM];  // idx与Advertising_Handle对应
    hci_events_handler_node_t hci_events_handler_node;
    hci_can_send_notification_node_t hci_cmd_notification_node;
    node_t *events_handler_list;
    fsm_t fsm;
    gap_state_context_t state_context;
} gap_context_t;
static gap_context_t gap_context = {0};

typedef enum gap_indication_e {
    GAP_IND_HCI_EVT_OPENED,
    GAP_IND_HCI_COMMAND_CAN_SEND_NOW,
    GAP_IND_HCI_EVENT_PACKET_RECEIVED,
} gap_indication_t;

// gap_ind_hci_evt_opened_param_t

// gap_ind_hci_command_can_send_now_param_t

typedef struct gap_ind_hci_event_packet_received_param_s {
    hci_event_packet_t *event_packet;
} gap_ind_hci_event_packet_received_param_t;

static void gap_state_idle_ind_hci_evt_opened(gap_context_t *context, void *param);
static void gap_state_initializing_ind_hci_command_can_send_now(gap_context_t *context, void *param);
static void gap_state_initializing_ind_hci_event_packet_received(gap_context_t *context, gap_ind_hci_event_packet_received_param_t *gap_ind_param);

fsm_table_t gap_fsm_table[] = {
    {GAP_STATE_IDLE, GAP_IND_HCI_EVT_OPENED, (void *)gap_state_idle_ind_hci_evt_opened},
    {GAP_STATE_INITIALIZING, GAP_IND_HCI_COMMAND_CAN_SEND_NOW, (void *)gap_state_initializing_ind_hci_command_can_send_now},
    {GAP_STATE_INITIALIZING, GAP_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_state_initializing_ind_hci_event_packet_received},
};

static uint8_t gap_peripheral_handle_alloc(gap_peripheral_context_t *context, uint8_t *peripheral_handle)
{
    uint8_t i = 0;

    if(context && peripheral_handle) {
        for(i = 0; i < GAP_ROLE_MAX_NUM; i++) {
            if(gap_context.role_context[i] == context) {
                DBG_EPRINTF("context=0x%x already created!!!\n", context);
                return false;
            }
        }
        for(i = 0; i < GAP_ROLE_MAX_NUM; i++) {
            if(!gap_context.role_context[i]) {
                gap_context.role_context[i] = context;
                peripheral_handle[0] = i;
                return true;
            }
        }
    }
    DBG_EPRINTF("gap_peripheral_handle_alloc failed!!! context=0x%x\n", context);
    return false;
}

static void gap_peripheral_handle_free(uint8_t peripheral_handle)
{
    if((peripheral_handle < GAP_ROLE_MAX_NUM) && (gap_context.role_context[peripheral_handle])) {
        gap_context.role_context[peripheral_handle] = NULL;
    }
    else {
        DBG_EPRINTF("peripheral_handle=0x%x GAP_ROLE_MAX_NUM=0x%x role_context=0x%x\n", peripheral_handle, GAP_ROLE_MAX_NUM, gap_context.role_context[peripheral_handle]);
    }
}

static gap_peripheral_context_t *gap_peripheral_context_find(uint8_t peripheral_handle)
{
    if((peripheral_handle < GAP_ROLE_MAX_NUM) && gap_context.role_context[peripheral_handle]) {
        return gap_context.role_context[peripheral_handle];
    }
    DBG_EPRINTF("peripheral_handle=0x%x does not exist!!!\n", peripheral_handle);
    return NULL;
}

static uint8_t gap_peripheral_handle_get(gap_peripheral_context_t *context, uint8_t *peripheral_handle)
{
    uint8_t i = 0;

    if(context && peripheral_handle) {
        for(i = 0; i < GAP_ROLE_MAX_NUM; i++) {
            if(gap_context.role_context[i] == context) {
                peripheral_handle[0] = i;
                return true;
            }
        }
    }
    DBG_EPRINTF("context=0x%x does not exist!!!\n", context);
    return false;
}

static void gap_call_events_handler(uint8_t event_id, void *param)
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

static void gap_hci_events_handler(uint16_t event_id, void *param, void *original_param)
{
    DBG_IPRINTF("gap_hci_events_handler: event_id=%x\n", event_id);
    if(event_id == HCI_EVT_OPENED) {
        fsm_indication(&gap_context.fsm, GAP_IND_HCI_EVT_OPENED, NULL);
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        gap_ind_hci_event_packet_received_param_t gap_ind_param = {0};

        gap_ind_param.event_packet = param;
        fsm_indication(&gap_context.fsm, GAP_IND_HCI_EVENT_PACKET_RECEIVED, &gap_ind_param);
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
            }
        }
    }
}

static void gap_peripheral_call_events_handler(gap_peripheral_context_t *context, uint8_t event_id, void *event_param)
{
    gap_peripheral_events_handler_node_t *handler_node = NULL;

    handler_node = (gap_peripheral_events_handler_node_t *)context->events_handler_list;
    while(handler_node) {
        DBG_IPRINTF("gap_peripheral_call_events_handler: context=0x%x event_id=0x%x\n", context, event_id);
        handler_node->handle(event_id, event_param, handler_node->original_param);
        handler_node = (gap_peripheral_events_handler_node_t *)handler_node->next;
    }
}

static void gap_peripheral_hci_can_send_notification_cb(void *param)
{
    fsm_indication(param, GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW, NULL);
}


static void gap_peripheral_hci_events_handler(uint16_t event_id, void *param, void *original_param)
{
    gap_peripheral_context_t *context = original_param;

    DBG_IPRINTF("gap_peripheral_hci_events_handler: event_id=%x\n", event_id);
    if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        gap_peripheral_ind_hci_event_packet_received_param_t gap_peripheral_ind_param = {0};

        gap_peripheral_ind_param.event_packet = param;
        fsm_indication(&context->fsm, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, &gap_peripheral_ind_param);
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        gap_peripheral_ind_hci_event_packet_received_param_t gap_peripheral_ind_param = {0};

        gap_peripheral_ind_param.event_packet = param;
        fsm_indication(&context->fsm, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, &gap_peripheral_ind_param);
    }
}

static void gap_peripheral_state_idle_ind_modes_enter(gap_peripheral_context_t *context, gap_peripheral_ind_modes_enter_param_t *gap_peripheral_ind_param)
{
    DBG_IPRINTF("gap_peripheral_state_idle_ind_modes_enter: context=0x%x\n", context);
    memcpy(context->Device_Name, gap_peripheral_ind_param->Device_Name, gap_peripheral_ind_param->device_name_len);
    context->device_name_len = gap_peripheral_ind_param->device_name_len;
    context->address_generation_mode = gap_peripheral_ind_param->address_generation_mode;
    memcpy(context->random_address_to_use, gap_peripheral_ind_param->random_address_to_use, sizeof(gap_peripheral_ind_param->random_address_to_use));
    memcpy(&context->modes, &gap_peripheral_ind_param->peripheral_modes, sizeof(context->modes));
    context->hci_cmd_notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
    context->hci_cmd_notification_node.param = &context->fsm;
    hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
    context->state_context.modes_entering.sending_code = HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE;
    fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_MODES_ENTERING);
}

static void gap_peripheral_state_modes_entering_ind_hci_command_can_send_now(gap_peripheral_context_t *context, void *gap_peripheral_ind_param)
{
    hci_cmd_packet_t *cmd_packet = NULL;

    DBG_IPRINTF("gap_peripheral_state_modes_entering_ind_hci_command_can_send_now: context=0x%x\n", context);
    if(context->state_context.modes_entering.sending_code == HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE) {
        HCI_LE_Set_Extended_Advertising_Parameters_v1_t *cmd_param = NULL;

        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Parameters_v2_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Parameters_v1;
        cmd_param->Advertising_Handle = context->Advertising_Handle;
        // only Extended Advertising
        if(context->modes.connection_mode == GAP_NON_CONNECTABLE_MODE) {
            cmd_param->Advertising_Event_Properties = 0x0;  // no Connectable and no scannable
        }
        else {
            cmd_param->Advertising_Event_Properties = 0x1;  // externded Connectable advertising
        }
        cmd_param->Primary_Advertising_Interval_Min[0] = 0x000200 & 0xFF;
        cmd_param->Primary_Advertising_Interval_Min[1] = (0x000200 >> 8) & 0xFF;
        cmd_param->Primary_Advertising_Interval_Min[2] = (0x000200 >> 16) & 0xFF;
        cmd_param->Primary_Advertising_Interval_Max[0] = 0x000300 & 0xFF;
        cmd_param->Primary_Advertising_Interval_Max[1] = (0x000300 >> 8) & 0xFF;
        cmd_param->Primary_Advertising_Interval_Max[2] = (0x000300 >> 16) & 0xFF;
        cmd_param->Primary_Advertising_Channel_Map = 0x7;
        if(context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_PUBLIC) {
            cmd_param->Own_Address_Type = 0x00;
        }
        else if(context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
            cmd_param->Own_Address_Type = 0x01;
            DBG_WPRINTF("Own_Address_Type=0x%x is not implemented!!!\n", cmd_param->Own_Address_Type);
        }
        else if(context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_RESOLVABLE_PRIVATE) {
            cmd_param->Own_Address_Type = 0x02;
            DBG_WPRINTF("Own_Address_Type=0x%x is not implemented!!!\n", cmd_param->Own_Address_Type);
        }
        cmd_param->Peer_Address_Type = 0;
        memset(cmd_param->Peer_Address, 0, sizeof(cmd_param->Peer_Address));
        cmd_param->Advertising_Filter_Policy = 0;  // Filter_Policy0
        cmd_param->Advertising_TX_Power = 0;
        cmd_param->Primary_Advertising_PHY = 1;  // PHY_LE_1M
        cmd_param->Secondary_Advertising_Max_Skip = 0;
        cmd_param->Secondary_Advertising_PHY = 2;  // PHY_LE_2M
        cmd_param->Advertising_SID = 1;
        cmd_param->Scan_Request_Notification_Enable = false;
        hci_cmd_packet_send(cmd_packet);

        context->hci_cmd_notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
        context->hci_cmd_notification_node.param = &context->fsm;
        hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
        context->state_context.modes_entering.sending_code = HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE;
    }
    else if(context->state_context.modes_entering.sending_code == HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE) {
        HCI_LE_Set_Extended_Advertising_Data_t *cmd_param = NULL;
        gap_advertising_data_builder_node_t *builder_node = NULL;

        // send adv data
        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE;
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Data;
        cmd_param->Advertising_Handle = context->Advertising_Handle;
        cmd_param->Operation = 0x3;
        cmd_param->Fragment_Preference = 0;
        // flag
        cmd_param->Advertising_Data[0] = 0x2;  // L
        cmd_param->Advertising_Data[1] = 0x01;  // T=flag
        // bit  Description
        // 0    LE Limited Discoverable Mode
        // 1    LE General Discoverable Mode
        // 2    BR/EDR Not Supported. Bit 37 of LMP Feature Mask Definitions (Page 0)
        // 3    Simultaneous LE and BR/EDR to Same Device Capable (Controller). Bit 49 of LMP Feature Mask Definitions (Page 0)
        // 4    Previously Used
        // 5..7 Reserved for future use
        cmd_param->Advertising_Data[2] = 0x4;
        if(context->modes.discovery_mode == GAP_NON_DISCOVERABLE_MODE) {
            cmd_param->Advertising_Data[2] &= 0x0C;
        }
        else if(context->modes.discovery_mode == GAP_LIMITED_DISCOVERABLE_MODE){
            cmd_param->Advertising_Data[2] &= 0x0C;
            cmd_param->Advertising_Data[2] |= 0x01;
        }
        else {
            //  GAP_GENERAL_DISCOVERABLE_MODE
            cmd_param->Advertising_Data[2] &= 0x0C;
            cmd_param->Advertising_Data[2] |= 0x02;
        }
        cmd_param->Advertising_Data_Length += 2+1;

        // Complete local name
        cmd_param->Advertising_Data[3] = context->device_name_len+1;  // L
        cmd_param->Advertising_Data[4] = 0x9;  // T=Complete local name
        memcpy(&cmd_param->Advertising_Data[5], context->Device_Name, context->device_name_len);
        cmd_param->Advertising_Data_Length += 2+context->device_name_len;

#if 1
        builder_node = (gap_advertising_data_builder_node_t *)context->advertising_data_builder_list;
        while(builder_node) {
            DBG_IPRINTF("gap_peripheral_call_advertising_data_builder\n");
            cmd_param->Advertising_Data_Length += builder_node->build(&cmd_param->Advertising_Data[cmd_param->Advertising_Data_Length], builder_node->original_param);
            builder_node = (gap_advertising_data_builder_node_t *)builder_node->next;
        }
#endif
        if(cmd_param->Advertising_Data_Length > 251) {
            DBG_EPRINTF("Advertising_Data_Length=0x%x > 251\n", cmd_param->Advertising_Data_Length);
            DBG_ASSERT(false);
        }

        // cmd_param->Advertising_Data_Length = 0x2+1 + context->device_name_len+1+1;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Data_t) - 1 + cmd_param->Advertising_Data_Length;
        hci_cmd_packet_send(cmd_packet);

        context->hci_cmd_notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
        context->hci_cmd_notification_node.param = &context->fsm;
        hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
        context->state_context.modes_entering.sending_code = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
    }
    else if(context->state_context.modes_entering.sending_code == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
        HCI_LE_Set_Extended_Advertising_Enable_t *cmd_param = NULL;
        gap_peripheral_evt_modes_enter_finished_param_t event_param = {0};

        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Enable;
        cmd_param->Enable = 1;  // enable
        cmd_param->Num_Sets = 1;
        cmd_param->Sets[0].Advertising_Handle = context->Advertising_Handle;
        cmd_param->Sets[0].Duration = 0;
        cmd_param->Sets[0].Max_Extended_Advertising_Events = 0;
        hci_cmd_packet_send(cmd_packet);

        fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_MODES_ENTERED);
        gap_peripheral_handle_get(context, &event_param.peripheral_handle);
        gap_peripheral_call_events_handler(context, GAP_PERIPHERAL_EVT_MODES_ENTER_FINISHED, &event_param);
    }
    else {
        DBG_WPRINTF("sending_code = 0x%x is not implemented!!!\n", context->state_context.modes_entering.sending_code);
    }
}

static void gap_peripheral_state_modes_entered_ind_modes_exit(gap_peripheral_context_t *context, void *param)
{
    DBG_IPRINTF("gap_peripheral_state_modes_entered_ind_modes_exit: context=0x%x\n", context);
    context->hci_cmd_notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
    context->hci_cmd_notification_node.param = &context->fsm;
    hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
    context->state_context.modes_exiting.sending_code = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
    fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_MODES_EXITING);
}

static void gap_peripheral_state_modes_entered_ind_hci_event_packet_received(gap_peripheral_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param)
{
    DBG_IPRINTF("gap_peripheral_state_modes_entered_ind_hci_event_packet_received: context=0x%x\n", context);
    if(gap_peripheral_ind_param->event_packet->header.Event_Code == HCI_META_EVENT_CODE) {
        uint8_t zero_array[6] = {0};

        if(gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_CONNECTION_COMPLETE_SUBEVENT_CODE) {
            HCI_LE_Connection_Complete_t *HCI_LE_Connection_Complete = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Connection_Complete;

            if(!HCI_LE_Connection_Complete->Status) {
                context->state_context.modes_entered.Connection_successfully_completed = true;
                context->state_context.modes_entered.Connection_Handle = HCI_LE_Connection_Complete->Connection_Handle;
                context->state_context.modes_entered.local_device_address_type = 0;  // Public Device Address
                memcpy(context->state_context.modes_entered.local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                context->state_context.modes_entered.peer_device_address_type = HCI_LE_Connection_Complete->Peer_Address_Type;
                memcpy(context->state_context.modes_entered.peer_device_address, HCI_LE_Connection_Complete->Peer_Address, sizeof(HCI_LE_Connection_Complete->Peer_Address));
            }
        }
        else if(gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE) {
            HCI_LE_Enhanced_Connection_Complete_v1_t *HCI_LE_Enhanced_Connection_Complete_v1 = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1;
            
            if(!HCI_LE_Enhanced_Connection_Complete_v1->Status) {
                context->state_context.modes_entered.Connection_successfully_completed = true;
                context->state_context.modes_entered.Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v1->Connection_Handle;
                if(memcmp(HCI_LE_Enhanced_Connection_Complete_v1->Local_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                    // the Controller generated a resolvable private address for the local device using a non-zero local IRK. Core5.4 P2252
                    context->state_context.modes_entered.local_device_address_type = 1;  // Random Device Address
                    memcpy(context->state_context.modes_entered.local_device_address, HCI_LE_Enhanced_Connection_Complete_v1->Local_Resolvable_Private_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v1->Local_Resolvable_Private_Address));
                }
                else if(context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_PUBLIC){
                    // Own_Address_Type == 0x00: Public Device Address
                    // Own_Address_Type == 0x02: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the public address.
                    context->state_context.modes_entered.local_device_address_type = 0;  // Public Device Address
                    memcpy(context->state_context.modes_entered.local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                }
                else if(context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
                    // Own_Address_Type == 0x01: Random Device Address
                    // Own_Address_Type == 0x03: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the random address from LE_Set_Advertising_Set_Random_Address.
                    context->state_context.modes_entered.local_device_address_type = 1;  // Randon Device Address
                    memcpy(context->state_context.modes_entered.local_device_address, context->random_address_to_use, sizeof(context->random_address_to_use));
                }
                if(memcmp(HCI_LE_Enhanced_Connection_Complete_v1->Peer_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                    // Resolvable Private Address being used by the peer device for this connection. This is only valid for Peer_Address_Type 0x02 and 0x03. For other Peer_Address_Type values, the Controller shall return all zeros.
                    context->state_context.modes_entered.peer_device_address_type = 1; // Random Device Address
                    memcpy(context->state_context.modes_entered.peer_device_address, HCI_LE_Enhanced_Connection_Complete_v1->Peer_Resolvable_Private_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v1->Peer_Resolvable_Private_Address));
                }
                else {
                    context->state_context.modes_entered.peer_device_address_type = HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address_Type;
                    memcpy(context->state_context.modes_entered.peer_device_address, HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address));
                }
            }
        }
        else if(gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_SUBEVENT_CODE) {
            HCI_LE_Enhanced_Connection_Complete_v2_t *HCI_LE_Enhanced_Connection_Complete_v2 = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v2;

            if(!HCI_LE_Enhanced_Connection_Complete_v2->Status && (HCI_LE_Enhanced_Connection_Complete_v2->Advertising_Handle == context->Advertising_Handle)) {
                context->state_context.modes_entered.Connection_successfully_completed = true;
                context->state_context.modes_entered.Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v2->Connection_Handle;
                if(memcmp(HCI_LE_Enhanced_Connection_Complete_v2->Local_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                    // the Controller generated a resolvable private address for the local device using a non-zero local IRK. Core5.4 P2252
                    context->state_context.modes_entered.local_device_address_type = 1;  // Random Device Address
                    memcpy(context->state_context.modes_entered.local_device_address, HCI_LE_Enhanced_Connection_Complete_v2->Local_Resolvable_Private_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v2->Local_Resolvable_Private_Address));
                }
                else if(context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
                    // Own_Address_Type == 0x00: Public Device Address
                    // Own_Address_Type == 0x02: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the public address.
                    context->state_context.modes_entered.local_device_address_type = 0;  // Public Device Address
                    memcpy(context->state_context.modes_entered.local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                }
                else if(context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
                    // Own_Address_Type == 0x01: Random Device Address
                    // Own_Address_Type == 0x03: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the random address from LE_Set_Advertising_Set_Random_Address.
                    context->state_context.modes_entered.local_device_address_type = 1;  // Randon Device Address
                    memcpy(context->state_context.modes_entered.local_device_address, context->random_address_to_use, sizeof(context->random_address_to_use));
                }
                if(memcmp(HCI_LE_Enhanced_Connection_Complete_v2->Peer_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                    // Resolvable Private Address being used by the peer device for this connection. This is only valid for Peer_Address_Type 0x02 and 0x03. For other Peer_Address_Type values, the Controller shall return all zeros.
                    context->state_context.modes_entered.peer_device_address_type = 1; // Random Device Address
                    memcpy(context->state_context.modes_entered.peer_device_address, HCI_LE_Enhanced_Connection_Complete_v2->Peer_Resolvable_Private_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v2->Peer_Resolvable_Private_Address));
                }
                else {
                    context->state_context.modes_entered.peer_device_address_type = HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address_Type;
                    memcpy(context->state_context.modes_entered.peer_device_address, HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address));
                }
            }
        }
        else if(gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ADVERTISING_SET_TERMINATED_SUBEVENT_CODE) {
            HCI_LE_Advertising_Set_Terminated_t *HCI_LE_Advertising_Set_Terminated = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Advertising_Set_Terminated;

            if(!HCI_LE_Advertising_Set_Terminated->Status && context->state_context.modes_entered.Connection_successfully_completed) {
                // a connection being created
                if((HCI_LE_Advertising_Set_Terminated->Connection_Handle == context->state_context.modes_entered.Connection_Handle)
                    && (HCI_LE_Advertising_Set_Terminated->Advertising_Handle == context->Advertising_Handle)) {
                    gap_peripheral_evt_connected_param_t param = {0};

                    context->Connection_Handle = context->state_context.modes_entered.Connection_Handle;
                    context->local_device_address_type = context->state_context.modes_entered.local_device_address_type;
                    memcpy(context->local_device_address, context->state_context.modes_entered.local_device_address, sizeof(context->local_device_address));
                    context->peer_device_address_type = context->state_context.modes_entered.peer_device_address_type;
                    memcpy(context->peer_device_address, context->state_context.modes_entered.peer_device_address, sizeof(context->peer_device_address));
                    fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_CONNECTED);
                    param.Connection_Handle = context->Connection_Handle;
                    param.peer_device_address_type = context->peer_device_address_type;
                    memcpy(param.peer_device_address, context->peer_device_address, sizeof(param.peer_device_address));
                    param.local_device_address_type = context->local_device_address_type;
                    memcpy(param.local_device_address, context->local_device_address, sizeof(param.local_device_address));
                    gap_peripheral_call_events_handler(context, GAP_PERIPHERAL_EVT_CONNECTED, &param);
                }
            }
            else if((HCI_LE_Advertising_Set_Terminated->Status == 0x3C) || (HCI_LE_Advertising_Set_Terminated->Status == 0x43)) {
                gap_peripheral_evt_modes_exited_param_t event_param = {0};

                // If advertising has terminated as a result of the advertising duration elapsing, the Status parameter shall be set to the error code Advertising Timeout (0x3C).
                // If advertising has terminated because the Max_Extended_Advertising_Events was reached, the Status parameter shall be set to the error code Limit Reached (0x43).
                fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_IDLE);
                gap_peripheral_handle_get(context, &event_param.peripheral_handle);
                gap_peripheral_call_events_handler(context, GAP_PERIPHERAL_EVT_MODES_EXITED, &event_param);
            }
        }
    }
}

static void gap_peripheral_state_modes_exiting_ind_hci_command_can_send_now(gap_peripheral_context_t *context, void *param)
{
    hci_cmd_packet_t *cmd_packet = NULL;

    DBG_IPRINTF("gap_peripheral_state_modes_exiting_ind_hci_command_can_send_now: context=0x%x\n", context);
    if(context->state_context.modes_entering.sending_code == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
        HCI_LE_Set_Extended_Advertising_Enable_t *cmd_param = NULL;
        gap_peripheral_evt_modes_exit_finished_param_t event_param = {0};

        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Enable;
        cmd_param->Enable = 0;  // disable
        cmd_param->Num_Sets = 1;
        cmd_param->Sets[0].Advertising_Handle = context->Advertising_Handle;
        cmd_param->Sets[0].Duration = 0;
        cmd_param->Sets[0].Max_Extended_Advertising_Events = 0;
        hci_cmd_packet_send(cmd_packet);

        fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_IDLE);
        DBG_IPRINTF("GAP_PERIPHERAL_EVT_MODES_EXIT_FINISHED\n");
        gap_peripheral_handle_get(context, &event_param.peripheral_handle);
        gap_peripheral_call_events_handler(context, GAP_PERIPHERAL_EVT_MODES_EXIT_FINISHED, &event_param);
    }
}

static void gap_peripheral_state_connected_ind_hci_event_packet_received(gap_peripheral_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param)
{
    DBG_IPRINTF("gap_peripheral_state_connected_ind_hci_event_packet_received: context=0x%x\n", context);
    if(gap_peripheral_ind_param->event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
        HCI_Disconnection_Complete_t *HCI_Disconnection_Complete = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_Disconnection_Complete;
        gap_peripheral_evt_disconnected_param_t event_param = {0};

        if(context->Connection_Handle == HCI_Disconnection_Complete->Connection_Handle) {
            if(!HCI_Disconnection_Complete->Status) {
                fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_IDLE);
                gap_peripheral_handle_get(context, &event_param.peripheral_handle);
                gap_peripheral_call_events_handler(context, GAP_PERIPHERAL_EVT_DISCONNECTED, &event_param);
            }
        }
    }
}

void gap_peripheral_events_handler_register(uint8_t peripheral_handle, gap_peripheral_events_handler_node_t *handler_node)
{
    gap_peripheral_context_t *context = NULL;

    context = gap_peripheral_context_find(peripheral_handle);
    if(context) {
        add_node_to_tail(&context->events_handler_list, (node_t *)handler_node);
    }
}

void gap_peripheral_events_handler_unregister(uint8_t peripheral_handle, gap_peripheral_events_handler_node_t *handler_node)
{
    gap_peripheral_context_t *context = NULL;

    context = gap_peripheral_context_find(peripheral_handle);
    if(context) {
        remove_node_form_list(&context->events_handler_list, (node_t *)handler_node);
    }
}

void gap_peripheral_create(uint8_t *peripheral_handle, gap_peripheral_context_t *context/*, gatt_server_context_t *gatt_server_context*/)
{
    if(gap_peripheral_handle_alloc(context, peripheral_handle)) {
        context->Advertising_Handle = peripheral_handle[0];
        context->hci_events_handler_node.original_param = context;
        context->hci_events_handler_node.handle = gap_peripheral_hci_events_handler;
        hci_events_handler_register(&context->hci_events_handler_node);
        fsm_init(&context->fsm, gap_peripheral_fsm_table, sizeof(gap_peripheral_fsm_table)/sizeof(gap_peripheral_fsm_table[0]), GAP_PERIPHERAL_STATE_IDLE, NULL, context);
        return ;
    }
    DBG_EPRINTF("context=0x%x create failed!!!\n", context);
}

void gap_peripheral_destory(uint8_t peripheral_handle)
{
    gap_peripheral_context_t *context = NULL;

    context = gap_peripheral_context_find(peripheral_handle);
    if(context) {
        hci_events_handler_unregister(&context->hci_events_handler_node);
        gap_peripheral_handle_free(peripheral_handle);
    }
}

void gap_peripheral_modes_enter(uint8_t peripheral_handle, gap_peripheral_modes_t *peripheral_modes, gap_address_generation_mode_t generation_mode, uint8_t *random_address_to_use, uint8_t *Device_Name)
{
    gap_peripheral_ind_modes_enter_param_t gap_ind_param = {0};
    gap_peripheral_context_t *context = NULL;
    uint8_t device_name_len = 0;

    context = gap_peripheral_context_find(peripheral_handle);
    if(context) {
        for(device_name_len = 0; device_name_len < GAP_DEVICE_NAME_MAX_SIZE; device_name_len++) {
            if(!Device_Name[device_name_len]) {
                break;
            }
        }
        memcpy(gap_ind_param.Device_Name, Device_Name, device_name_len);
        gap_ind_param.device_name_len = device_name_len;
        memcpy(&gap_ind_param.peripheral_modes, peripheral_modes, sizeof(gap_ind_param.peripheral_modes));
        gap_ind_param.address_generation_mode = generation_mode;
        if(random_address_to_use) {
            memcpy(gap_ind_param.random_address_to_use, random_address_to_use, sizeof(gap_ind_param.random_address_to_use));
        }
        fsm_indication(&context->fsm, GAP_PERIPHERAL_IND_MODES_ENTER, &gap_ind_param);
    }
}

void gap_peripheral_modes_exit(uint8_t peripheral_handle)
{
    gap_peripheral_context_t *context = NULL;

    context = gap_peripheral_context_find(peripheral_handle);
    if(context) {
        fsm_indication(&context->fsm, GAP_PERIPHERAL_IND_MODES_EXIT, NULL);
    }
}

void gap_peripheral_advertising_data_builder_register(uint8_t peripheral_handle, gap_advertising_data_builder_node_t *builder_node)
{
    gap_peripheral_context_t *context = NULL;

    context = gap_peripheral_context_find(peripheral_handle);
    if(context) {
        add_node_to_tail(&context->advertising_data_builder_list, (node_t *)builder_node);
    }
}

void gap_peripheral_advertising_data_builder_unregister(uint8_t peripheral_handle, gap_advertising_data_builder_node_t *builder_node)
{
    gap_peripheral_context_t *context = NULL;

    context = gap_peripheral_context_find(peripheral_handle);
    if(context) {
        remove_node_form_list(&context->advertising_data_builder_list, (node_t *)builder_node);
    }
}

uint8_t gap_ad_structure_build(uint8_t *buffer, uint8_t ad_type, uint8_t *ad_data, uint8_t data_len)
{
    buffer[0] = data_len + sizeof(ad_type);  // length
    buffer[1] = ad_type;
    memcpy(&buffer[2], ad_data, data_len);
    return data_len + 2;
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
    gap_context.hci_events_handler_node.handle = gap_hci_events_handler;
    hci_events_handler_register(&gap_context.hci_events_handler_node);
}
