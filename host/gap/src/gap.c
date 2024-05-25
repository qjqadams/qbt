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
#define MAX_SIZE_GAP_DEVICE_NAME  (16)

typedef struct gap_broadcaster_role_info_s {
} gap_broadcaster_role_info_t;

typedef struct gap_observer_role_info_s {
} gap_observer_role_info_t;


typedef struct gap_central_role_info_s {
} gap_central_role_info_t;

typedef enum gap_peripheral_state_s {
    GAP_PERIPHERAL_STATE_IDLE,
    GAP_PERIPHERAL_STATE_MODES_ENTERING,
    GAP_PERIPHERAL_STATE_MODES_ENTERED,
    GAP_PERIPHERAL_STATE_MODES_EXITING,
    GAP_PERIPHERAL_STATE_CONNECTED,
} gap_peripheral_state_t;

// gap_state_idle_context_t

typedef struct gap_peripheral_state_modes_entering_context_s {
    hci_cmd_code_t sending_code;
} gap_peripheral_state_modes_entering_context_t;

typedef struct gap_peripheral_state_modes_entered_context_s {
    uint8_t Connection_successfully_completed;
    // LE_Connection_Complete event param
    uint16_t Connection_Handle;
    uint8_t peer_device_address_type;
    uint8_t peer_device_address[6];
    uint8_t local_device_address_type;
    uint8_t local_device_address[6];
} gap_peripheral_state_modes_entered_context_t;

typedef struct gap_peripheral_state_modes_exiting_context_S {
    hci_cmd_code_t sending_code;
} gap_peripheral_state_modes_exiting_context_t;

// gap_peripheral_state_connected_context_t

typedef union gap_peripheral_state_context_u {
    gap_peripheral_state_modes_entering_context_t modes_entering;
    gap_peripheral_state_modes_entered_context_t modes_entered;
    gap_peripheral_state_modes_exiting_context_t modes_exiting;
} gap_peripheral_state_context_t;

typedef struct gap_peripheral_role_info_s {
    uint8_t Advertising_Handle;
    // TODO: Which address type should be used, Static address, Private address or Public Private address?
    uint16_t Connection_Handle;
    uint8_t peer_device_address_type;
    uint8_t peer_device_address[6];
    gap_peripheral_modes_t modes;
    gap_peripheral_state_context_t state_context;
} gap_peripheral_role_info_t;

typedef struct gap_role_info_u{
    uint8_t is_valid;
    gap_role_t role;
    uint8_t role_handle;
    fsm_t fsm;
    uint8_t Device_Name[MAX_SIZE_GAP_DEVICE_NAME];
    uint8_t device_name_len;
    uint8_t Own_Address_Type;
    uint8_t Random_Address[6];
    uint8_t local_device_address_type;
    uint8_t local_device_address[6];
    hci_can_send_notification_node_t hci_cmd_notification_node;
    union {
        gap_broadcaster_role_info_t broadcaster;
        gap_observer_role_info_t observer;
        gap_peripheral_role_info_t peripheral;
        gap_central_role_info_t central;
    } role_info;
} gap_role_context_t;

typedef enum gap_peripheral_indication_e {
    GAP_PERIPHERAL_IND_MODES_ENTER,
    GAP_PERIPHERAL_IND_MODES_EXIT,
    GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW,
    GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED,
} gap_peripheral_indication_t;

typedef struct gap_peripheral_ind_modes_enter_param_s {
    gap_peripheral_modes_t peripheral_modes;
    uint8_t Device_Name[MAX_SIZE_GAP_DEVICE_NAME];
    uint8_t device_name_len;
    uint8_t Own_Address_Type;
    uint8_t Random_Address[6];
} gap_peripheral_ind_modes_enter_param_t;

// gap_peripheral_ind_modes_exit_param_t
// gap_peripheral_ind_hci_command_can_send_now_param_t

typedef struct gap_peripheral_ind_hci_event_packet_received_param_s {
    hci_event_packet_t *event_packet;
} gap_peripheral_ind_hci_event_packet_received_param_t;

static void gap_peripheral_state_idle_ind_modes_enter(gap_role_context_t *context, gap_peripheral_ind_modes_enter_param_t *gap_peripheral_ind_param);
static void gap_peripheral_state_modes_entering_ind_hci_command_can_send_now(gap_role_context_t *context, void *param);
static void gap_peripheral_state_modes_entering_ind_hci_event_packet_received(gap_role_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param);
static void gap_peripheral_state_modes_entered_ind_modes_exit(gap_role_context_t *context, void *param);
static void gap_peripheral_state_modes_entered_ind_hci_event_packet_received(gap_role_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param);
static void gap_peripheral_state_modes_exiting_ind_hci_command_can_send_now(gap_role_context_t *context, void *param);
static void gap_peripheral_state_modes_exiting_ind_hci_event_packet_received(gap_role_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param);
static void gap_peripheral_state_connected_ind_hci_event_packet_received(gap_role_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param);

fsm_table_t gap_peripheral_fsm_table[] = {
    {GAP_PERIPHERAL_STATE_IDLE, GAP_PERIPHERAL_IND_MODES_ENTER, (void *)gap_peripheral_state_idle_ind_modes_enter},
    {GAP_PERIPHERAL_STATE_MODES_ENTERING, GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW, (void *)gap_peripheral_state_modes_entering_ind_hci_command_can_send_now},
    {GAP_PERIPHERAL_STATE_MODES_ENTERING, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_peripheral_state_modes_entering_ind_hci_event_packet_received},
    {GAP_PERIPHERAL_STATE_MODES_ENTERED, GAP_PERIPHERAL_IND_MODES_EXIT, (void *)gap_peripheral_state_modes_entered_ind_modes_exit},
    {GAP_PERIPHERAL_STATE_MODES_ENTERED, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_peripheral_state_modes_entered_ind_hci_event_packet_received},
    {GAP_PERIPHERAL_STATE_MODES_EXITING, GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW, (void *)gap_peripheral_state_modes_exiting_ind_hci_command_can_send_now},
    {GAP_PERIPHERAL_STATE_MODES_EXITING, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_peripheral_state_modes_exiting_ind_hci_event_packet_received},
    {GAP_PERIPHERAL_STATE_CONNECTED, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_peripheral_state_connected_ind_hci_event_packet_received},
};

typedef enum gap_state_s {
    GAP_STATE_IDLE,
    GAP_STATE_INITIALIZING,
    GAP_STATE_OPEN,
    GAP_STATE_PERIPHERAL_ONGOING,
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
    gap_role_context_t role_context[MAX_NUM_GAP_ROLE];
    hci_events_handler_node_t hci_events_handler_node;
    hci_can_send_notification_node_t hci_cmd_notification_node;
    node_t *events_handler_list;
    fsm_t fsm;
    gap_state_context_t state_context;
} gap_context_t;
static gap_context_t gap_context = {0};

typedef enum gap_indication_e {
    GAP_IND_HCI_EVT_OPENED,
    GAP_IND_PERIPHERAL_MODES_ENTER,
    GAP_IND_PERIPHERAL_MODES_ENTERED,
    GAP_IND_PERIPHERAL_MODES_EXIT,
    GAP_IND_PERIPHERAL_MODES_EXITED,
    GAP_IND_HCI_COMMAND_CAN_SEND_NOW,
    GAP_IND_HCI_EVENT_PACKET_RECEIVED,
} gap_indication_t;

// gap_ind_hci_evt_opened_param_t

typedef struct gap_ind_peripheral_modes_enter_param_s {
    gap_role_context_t *role_context;
    gap_peripheral_modes_t peripheral_modes;
    uint8_t Device_Name[MAX_SIZE_GAP_DEVICE_NAME];
    uint8_t device_name_len;
    uint8_t Own_Address_Type;
    uint8_t Random_Address[6];
} gap_ind_peripheral_modes_enter_param_t;

// gap_ind_peripheral_modes_entered_param_t

typedef struct gap_ind_peripheral_modes_exit_param_s {
    gap_role_context_t *role_context;
} gap_ind_peripheral_modes_exit_param_t;

// gap_ind_peripheral_modes_exited_param_t
// gap_ind_hci_command_can_send_now_param_t

typedef struct gap_ind_hci_event_packet_received_param_s {
    hci_event_packet_t *event_packet;
} gap_ind_hci_event_packet_received_param_t;

static void gap_state_idle_ind_hci_evt_opened(gap_context_t *context, void *param);
static void gap_state_initializing_ind_hci_command_can_send_now(gap_context_t *context, void *param);
static void gap_state_initializing_ind_hci_event_packet_received(gap_context_t *context, gap_ind_hci_event_packet_received_param_t *gap_ind_param);
static void gap_state_open_ind_peripheral_modes_enter(gap_context_t *context, gap_ind_peripheral_modes_enter_param_t *gap_ind_param);
static void gap_state_peripheral_ongoing_ind_peripheral_modes_entered(gap_context_t *context, void *gap_ind_param);
static void gap_state_open_ind_peripheral_modes_exit(gap_context_t *context, gap_ind_peripheral_modes_exit_param_t *gap_ind_param);
static void gap_state_peripheral_ongoing_ind_peripheral_modes_exited(gap_context_t *context, void *gap_ind_param);

fsm_table_t gap_fsm_table[] = {
    {GAP_STATE_IDLE, GAP_IND_HCI_EVT_OPENED, (void *)gap_state_idle_ind_hci_evt_opened},
    {GAP_STATE_INITIALIZING, GAP_IND_HCI_COMMAND_CAN_SEND_NOW, (void *)gap_state_initializing_ind_hci_command_can_send_now},
    {GAP_STATE_INITIALIZING, GAP_IND_HCI_EVENT_PACKET_RECEIVED, (void *)gap_state_initializing_ind_hci_event_packet_received},
    {GAP_STATE_OPEN, GAP_IND_PERIPHERAL_MODES_ENTER, (void *)gap_state_open_ind_peripheral_modes_enter},
    {GAP_STATE_PERIPHERAL_ONGOING, GAP_IND_PERIPHERAL_MODES_ENTERED, (void *)gap_state_peripheral_ongoing_ind_peripheral_modes_entered},
    {GAP_STATE_OPEN, GAP_IND_PERIPHERAL_MODES_EXIT, (void *)gap_state_open_ind_peripheral_modes_exit},
    {GAP_STATE_PERIPHERAL_ONGOING, GAP_IND_PERIPHERAL_MODES_EXITED, (void *)gap_state_peripheral_ongoing_ind_peripheral_modes_exited},
};

static uint8_t Device_Name[16] = {'t', 'e', 's', 't', '_', 'q', 'j', 'q'};
static uint8_t device_name_len = sizeof("test_qjq") - 1;
static uint8_t Appearance[2] = {0};
typedef struct peripheral_preferred_connection_parameters_s {
    uint16_t Interval_Min;
    uint16_t Interval_Max;
    uint16_t Latency;
    uint16_t Timeout;
} __attribute__((packed)) peripheral_preferred_connection_parameters_t;
static peripheral_preferred_connection_parameters_t peripheral_preferred_connection_parameters = {0};
static uint8_t Central_Address_Resolution = 0;
static uint8_t Resolvable_Private_Address_Only = 0;
typedef struct key_material_format_s {
    uint8_t Session_Key[16];
    uint8_t IV[8];
} __attribute__((packed)) key_material_format_t;
key_material_format_t Encrypted_Data_Key_Material = {0};
// Each Security Level Requirement consists of a Security Mode field followed by a Security Level field. 
typedef struct security_level_requirements_s {
    uint8_t Security_Mode;
    uint8_t Security_Level;
} __attribute__((packed)) security_level_requirements_t;
security_level_requirements_t LE_GATT_Security_Levels[1];

static gap_role_context_t *gap_role_context_get_by_handle(uint8_t gap_role_handle)
{
    if((gap_role_handle < MAX_NUM_GAP_ROLE) && (gap_context.role_context[gap_role_handle].is_valid)) {
        return &gap_context.role_context[gap_role_handle];
    }
    return NULL;
}

#if 0
static void gap_role_context_remove_by_handle(uint8_t gap_role_handle)
{
    if(gap_role_handle < MAX_NUM_GAP_ROLE && gap_context.role_context[gap_role_handle].is_valid) {
        gap_context.role_context[gap_role_handle].is_valid = false;
    }
}
#endif

static gap_role_context_t *gap_empty_role_context_get(uint8_t *role_index)
{
    uint8_t i = 0;

	for(; i < MAX_NUM_GAP_ROLE; i++) {
		if(!gap_context.role_context[i].is_valid) {
			gap_context.role_context[i].is_valid = true;
			*role_index = i;
			return &gap_context.role_context[i];
		}
	}
	return NULL;
}

static void gap_call_events_handler(uint8_t event_id, void *param)
{
    node_t *node_tmp = gap_context.events_handler_list;
    gap_events_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (gap_events_handler_node_t *)node_tmp;
        DBG_IPRINTF("gap_call_events_handler\n");
        handler_node->handle(event_id, param);
        node_tmp = node_tmp->next;
    }
}

static void gap_hci_can_send_notification_cb(void *param)
{
    fsm_indication(param, GAP_IND_HCI_COMMAND_CAN_SEND_NOW, NULL);
}

static void gap_state_idle_ind_hci_evt_opened(gap_context_t *context, void *param)
{
    context->hci_cmd_notification_node.cb = gap_hci_can_send_notification_cb;
    context->hci_cmd_notification_node.param = &context->fsm;
    hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
    context->state_context.initializing.sending_code = HCI_READ_BD_ADDR_OPCODE;  // todo
    fsm_state_change(&context->fsm, GAP_STATE_INITIALIZING);
}

static void gap_state_initializing_ind_hci_command_can_send_now(gap_context_t *context, void *param)
{
    hci_cmd_packet_t *cmd_packet = NULL;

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
    if(gap_ind_param->event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
        HCI_Command_Complete_t *HCI_Command_Complete =  &gap_ind_param->event_packet->Event_Parameter.HCI_Command_Complete;

        if(HCI_Command_Complete->Command_Opcode == HCI_READ_BD_ADDR_OPCODE) {
            if(!HCI_Command_Complete->Return_Parameters.HCI_Read_BD_ADDR_Return.Status) {
                memcpy(context->public_device_address, HCI_Command_Complete->Return_Parameters.HCI_Read_BD_ADDR_Return.BD_ADDR, sizeof(context->public_device_address));
                fsm_state_change(&context->fsm, GAP_STATE_OPEN);
                gap_call_events_handler(GAP_EVT_OPENED, NULL);
            }
        }
    }
}

static void gap_state_open_ind_peripheral_modes_enter(gap_context_t *context, gap_ind_peripheral_modes_enter_param_t *gap_ind_param)
{
    gap_peripheral_ind_modes_enter_param_t gap_peripheral_ind_param = {0};

    fsm_state_change(&context->fsm ,GAP_STATE_PERIPHERAL_ONGOING);
    gap_peripheral_ind_param.device_name_len = gap_ind_param->device_name_len;
    memcpy(gap_peripheral_ind_param.Device_Name, gap_ind_param->Device_Name, gap_ind_param->device_name_len);
    memcpy(&gap_peripheral_ind_param.peripheral_modes, &gap_ind_param->peripheral_modes, sizeof(gap_peripheral_ind_param.peripheral_modes));
    gap_peripheral_ind_param.Own_Address_Type = gap_ind_param->Own_Address_Type;
    memcpy(gap_peripheral_ind_param.Random_Address, gap_ind_param->Random_Address, sizeof(gap_peripheral_ind_param.Random_Address));
    fsm_indication(&gap_ind_param->role_context->fsm, GAP_PERIPHERAL_IND_MODES_ENTER, &gap_peripheral_ind_param);
}

static void gap_state_peripheral_ongoing_ind_peripheral_modes_entered(gap_context_t *context, void *gap_ind_param)
{
    fsm_state_change(&context->fsm ,GAP_STATE_OPEN);
}

static void gap_state_open_ind_peripheral_modes_exit(gap_context_t *context, gap_ind_peripheral_modes_exit_param_t *gap_ind_param)
{
    fsm_state_change(&context->fsm ,GAP_STATE_PERIPHERAL_ONGOING);
    fsm_indication(&gap_ind_param->role_context->fsm, GAP_PERIPHERAL_IND_MODES_EXIT, NULL);
}

static void gap_state_peripheral_ongoing_ind_peripheral_modes_exited(gap_context_t *context, void *gap_ind_param)
{
    fsm_state_change(&context->fsm ,GAP_STATE_OPEN);
}

static void gap_fsm_other_handle(gap_context_t *context, void *param)
{
    DBG_EPRINTF("unknow state!!!\n");
}

static void gap_peripheral_hci_can_send_notification_cb(void *param)
{
    fsm_indication(param, GAP_PERIPHERAL_IND_HCI_COMMAND_CAN_SEND_NOW, NULL);
}

static void gap_peripheral_state_idle_ind_modes_enter(gap_role_context_t *context, gap_peripheral_ind_modes_enter_param_t *gap_peripheral_ind_param)
{
    context->device_name_len = gap_peripheral_ind_param->device_name_len;
    memcpy(context->Device_Name, gap_peripheral_ind_param->Device_Name, gap_peripheral_ind_param->device_name_len);
    memcpy(&context->role_info.peripheral.modes, &gap_peripheral_ind_param->peripheral_modes, sizeof(context->role_info.peripheral.modes));
    context->Own_Address_Type = gap_peripheral_ind_param->Own_Address_Type;
    memcpy(context->Random_Address, gap_peripheral_ind_param->Random_Address, sizeof(context->Random_Address));
    context->hci_cmd_notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
    context->hci_cmd_notification_node.param = &context->fsm;
    hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
    context->role_info.peripheral.state_context.modes_entering.sending_code = HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE;
    fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_MODES_ENTERING);
}

static void gap_peripheral_state_modes_entering_ind_hci_command_can_send_now(gap_role_context_t *context, void *param)
{
    hci_cmd_packet_t *cmd_packet = NULL;

    if(context->role_info.peripheral.state_context.modes_entering.sending_code == HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE) {
        HCI_LE_Set_Extended_Advertising_Parameters_v1_t *cmd_param = NULL;

        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Parameters_v2_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Parameters_v1;
        cmd_param->Advertising_Handle = context->role_info.peripheral.Advertising_Handle;
        // only Extended Advertising
        if(context->role_info.peripheral.modes.connection_mode == GAP_NON_CONNECTABLE_MODE) {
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
        cmd_param->Own_Address_Type = 0;  // public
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
    }
    else if(context->role_info.peripheral.state_context.modes_entering.sending_code == HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE) {
        HCI_LE_Set_Extended_Advertising_Data_t *cmd_param = NULL;
        uint8_t i = 0;

        // send adv data
        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE;
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Data;
        cmd_param->Advertising_Handle = context->role_info.peripheral.Advertising_Handle;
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
        if(context->role_info.peripheral.modes.discovery_mode == GAP_NON_DISCOVERABLE_MODE) {
            cmd_param->Advertising_Data[2] &= 0x0C;
        }
        else if(context->role_info.peripheral.modes.discovery_mode == GAP_LIMITED_DISCOVERABLE_MODE){
            cmd_param->Advertising_Data[2] &= 0x0C;
            cmd_param->Advertising_Data[2] |= 0x01;
        }
        else {
            //  GAP_GENERAL_DISCOVERABLE_MODE
            cmd_param->Advertising_Data[2] &= 0x0C;
            cmd_param->Advertising_Data[2] |= 0x02;
        }
        // Complete local name
        cmd_param->Advertising_Data[3] = context->device_name_len+1;  // L
        cmd_param->Advertising_Data[4] = 0x9;  // T=Complete local name
        memcpy(&cmd_param->Advertising_Data[5], context->Device_Name, context->device_name_len);
        DBG_IPRINTF("gap_peripheral_mode_fsm: Advertising name=%s %s i=0x%x\n", &cmd_param->Advertising_Data[5], context->Device_Name, i);
        cmd_param->Advertising_Data_Length = 0x2+1 + context->device_name_len+1+1;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Data_t) - 1 + cmd_param->Advertising_Data_Length;
        hci_cmd_packet_send(cmd_packet);
    }
    else if(context->role_info.peripheral.state_context.modes_entering.sending_code == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
        HCI_LE_Set_Extended_Advertising_Enable_t *cmd_param = NULL;

        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Enable;
        cmd_param->Enable = 1;  // enable
        cmd_param->Num_Sets = 1;
        cmd_param->Sets[0].Advertising_Handle = context->role_info.peripheral.Advertising_Handle;
        cmd_param->Sets[0].Duration = 0;
        cmd_param->Sets[0].Max_Extended_Advertising_Events = 0;
        hci_cmd_packet_send(cmd_packet);
    }
    else {
        DBG_WPRINTF("sending_code = 0x%x is not implemented!!!\n", context->role_info.peripheral.state_context.modes_entering.sending_code);
    }
}

static void gap_peripheral_state_modes_entering_ind_hci_event_packet_received(gap_role_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param)
{
    if(gap_peripheral_ind_param->event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
        HCI_Command_Complete_t *HCI_Command_Complete =  &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_Command_Complete;

        if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE) {
            if(!HCI_Command_Complete->Return_Parameters.HCI_LE_Set_Extended_Advertising_Parameters_Return.Status) {
                context->hci_cmd_notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
                context->hci_cmd_notification_node.param = &context->fsm;
                hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
                context->role_info.peripheral.state_context.modes_entering.sending_code = HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE;
            }
        }
        else if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE) {
            if(!HCI_Command_Complete->Return_Parameters.HCI_LE_Set_Extended_Advertising_Data_Return.Status) {
                context->hci_cmd_notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
                context->hci_cmd_notification_node.param = &context->fsm;
                hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
                context->role_info.peripheral.state_context.modes_entering.sending_code = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
            }
        }
        else if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
            if(!HCI_Command_Complete->Return_Parameters.HCI_LE_Set_Extended_Advertising_Enable_Return.Status) {
                gap_evt_peripheral_modes_enter_finished_param_t param = {0};

                fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_MODES_ENTERED);
                fsm_indication(&gap_context.fsm, GAP_IND_PERIPHERAL_MODES_ENTERED, NULL);
                DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED\n");
                param.Advertising_Handle = context->role_info.peripheral.Advertising_Handle;
                gap_call_events_handler(GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED, &param);
            }
        }
    }
}

static void gap_peripheral_state_modes_entered_ind_modes_exit(gap_role_context_t *context, void *param)
{
    context->hci_cmd_notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
    context->hci_cmd_notification_node.param = &context->fsm;
    hci_cmd_can_send_notification_add(&context->hci_cmd_notification_node);
    context->role_info.peripheral.state_context.modes_exiting.sending_code = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
    fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_MODES_EXITING);
}

static void gap_peripheral_state_modes_entered_ind_hci_event_packet_received(gap_role_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param)
{
    if(gap_peripheral_ind_param->event_packet->header.Event_Code == HCI_META_EVENT_CODE) {
        uint8_t zero_array[6] = {0};

        if(gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_CONNECTION_COMPLETE_SUBEVENT_CODE) {
            HCI_LE_Connection_Complete_t *HCI_LE_Connection_Complete = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Connection_Complete;

            if(!HCI_LE_Connection_Complete->Status) {
                context->role_info.peripheral.state_context.modes_entered.Connection_successfully_completed = true;
                context->role_info.peripheral.state_context.modes_entered.Connection_Handle = HCI_LE_Connection_Complete->Connection_Handle;
                context->role_info.peripheral.state_context.modes_entered.local_device_address_type = 0;  // Public Device Address
                memcpy(context->role_info.peripheral.state_context.modes_entered.local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                context->role_info.peripheral.state_context.modes_entered.peer_device_address_type = HCI_LE_Connection_Complete->Peer_Address_Type;
                memcpy(context->role_info.peripheral.state_context.modes_entered.peer_device_address, HCI_LE_Connection_Complete->Peer_Address, sizeof(HCI_LE_Connection_Complete->Peer_Address));
            }
        }
        else if(gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE) {
            HCI_LE_Enhanced_Connection_Complete_v1_t *HCI_LE_Enhanced_Connection_Complete_v1 = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1;
            
            if(!HCI_LE_Enhanced_Connection_Complete_v1->Status) {
                context->role_info.peripheral.state_context.modes_entered.Connection_successfully_completed = true;
                context->role_info.peripheral.state_context.modes_entered.Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v1->Connection_Handle;
                if(memcmp(HCI_LE_Enhanced_Connection_Complete_v1->Local_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                    // the Controller generated a resolvable private address for the local device using a non-zero local IRK. Core5.4 P2252
                    context->role_info.peripheral.state_context.modes_entered.local_device_address_type = 1;  // Random Device Address
                    memcpy(context->role_info.peripheral.state_context.modes_entered.local_device_address, HCI_LE_Enhanced_Connection_Complete_v1->Local_Resolvable_Private_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v1->Local_Resolvable_Private_Address));
                }
                else if((context->Own_Address_Type == 0x00) || (context->Own_Address_Type == 0x02)){
                    // Own_Address_Type == 0x00: Public Device Address
                    // Own_Address_Type == 0x02: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the public address.
                    context->role_info.peripheral.state_context.modes_entered.local_device_address_type = 0;  // Public Device Address
                    memcpy(context->role_info.peripheral.state_context.modes_entered.local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                }
                else {
                    // Own_Address_Type == 0x01: Random Device Address
                    // Own_Address_Type == 0x03: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the random address from LE_Set_Advertising_Set_Random_Address.
                    context->role_info.peripheral.state_context.modes_entered.local_device_address_type = 1;  // Randon Device Address
                    memcpy(context->role_info.peripheral.state_context.modes_entered.local_device_address, context->Random_Address, sizeof(context->Random_Address));
                }
                if(memcmp(HCI_LE_Enhanced_Connection_Complete_v1->Peer_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                    // Resolvable Private Address being used by the peer device for this connection. This is only valid for Peer_Address_Type 0x02 and 0x03. For other Peer_Address_Type values, the Controller shall return all zeros.
                    context->role_info.peripheral.state_context.modes_entered.peer_device_address_type = 1; // Random Device Address
                    memcpy(context->role_info.peripheral.state_context.modes_entered.peer_device_address, HCI_LE_Enhanced_Connection_Complete_v1->Peer_Resolvable_Private_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v1->Peer_Resolvable_Private_Address));
                }
                else {
                    context->role_info.peripheral.state_context.modes_entered.peer_device_address_type = HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address_Type;
                    memcpy(context->role_info.peripheral.state_context.modes_entered.peer_device_address, HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address));
                }
            }
        }
        else if(gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_SUBEVENT_CODE) {
            HCI_LE_Enhanced_Connection_Complete_v2_t *HCI_LE_Enhanced_Connection_Complete_v2 = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v2;

            if(!HCI_LE_Enhanced_Connection_Complete_v2->Status && (HCI_LE_Enhanced_Connection_Complete_v2->Advertising_Handle == context->role_info.peripheral.Advertising_Handle)) {
                context->role_info.peripheral.state_context.modes_entered.Connection_successfully_completed = true;
                context->role_info.peripheral.state_context.modes_entered.Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v2->Connection_Handle;
                if(memcmp(HCI_LE_Enhanced_Connection_Complete_v2->Local_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                    // the Controller generated a resolvable private address for the local device using a non-zero local IRK. Core5.4 P2252
                    context->role_info.peripheral.state_context.modes_entered.local_device_address_type = 1;  // Random Device Address
                    memcpy(context->role_info.peripheral.state_context.modes_entered.local_device_address, HCI_LE_Enhanced_Connection_Complete_v2->Local_Resolvable_Private_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v2->Local_Resolvable_Private_Address));
                }
                else if((context->Own_Address_Type == 0x00) || (context->Own_Address_Type == 0x02)){
                    // Own_Address_Type == 0x00: Public Device Address
                    // Own_Address_Type == 0x02: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the public address.
                    context->role_info.peripheral.state_context.modes_entered.local_device_address_type = 0;  // Public Device Address
                    memcpy(context->role_info.peripheral.state_context.modes_entered.local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                }
                else {
                    // Own_Address_Type == 0x01: Random Device Address
                    // Own_Address_Type == 0x03: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the random address from LE_Set_Advertising_Set_Random_Address.
                    context->role_info.peripheral.state_context.modes_entered.local_device_address_type = 1;  // Randon Device Address
                    memcpy(context->role_info.peripheral.state_context.modes_entered.local_device_address, context->Random_Address, sizeof(context->Random_Address));
                }
                if(memcmp(HCI_LE_Enhanced_Connection_Complete_v2->Peer_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                    // Resolvable Private Address being used by the peer device for this connection. This is only valid for Peer_Address_Type 0x02 and 0x03. For other Peer_Address_Type values, the Controller shall return all zeros.
                    context->role_info.peripheral.state_context.modes_entered.peer_device_address_type = 1; // Random Device Address
                    memcpy(context->role_info.peripheral.state_context.modes_entered.peer_device_address, HCI_LE_Enhanced_Connection_Complete_v2->Peer_Resolvable_Private_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v2->Peer_Resolvable_Private_Address));
                }
                else {
                    context->role_info.peripheral.state_context.modes_entered.peer_device_address_type = HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address_Type;
                    memcpy(context->role_info.peripheral.state_context.modes_entered.peer_device_address, HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address, sizeof(HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address));
                }
            }
        }
        else if(gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ADVERTISING_SET_TERMINATED_SUBEVENT_CODE) {
            HCI_LE_Advertising_Set_Terminated_t *HCI_LE_Advertising_Set_Terminated = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_LE_Advertising_Set_Terminated;

            if(!HCI_LE_Advertising_Set_Terminated->Status && context->role_info.peripheral.state_context.modes_entered.Connection_successfully_completed) {
                // a connection being created
                if((HCI_LE_Advertising_Set_Terminated->Connection_Handle == context->role_info.peripheral.state_context.modes_entered.Connection_Handle)
                    && (HCI_LE_Advertising_Set_Terminated->Advertising_Handle == context->role_info.peripheral.Advertising_Handle)) {
                    gap_evt_peripheral_connected_param_t param = {0};

                    context->role_info.peripheral.Connection_Handle = context->role_info.peripheral.state_context.modes_entered.Connection_Handle;
                    context->local_device_address_type = context->role_info.peripheral.state_context.modes_entered.local_device_address_type;
                    memcpy(context->local_device_address, context->role_info.peripheral.state_context.modes_entered.local_device_address, sizeof(context->local_device_address));
                    context->role_info.peripheral.peer_device_address_type = context->role_info.peripheral.state_context.modes_entered.peer_device_address_type;
                    memcpy(context->role_info.peripheral.peer_device_address, context->role_info.peripheral.state_context.modes_entered.peer_device_address, sizeof(context->role_info.peripheral.peer_device_address));
                    fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_CONNECTED);
                    param.Connection_Handle = context->role_info.peripheral.Connection_Handle;
                    param.Advertising_Handle = context->role_info.peripheral.Advertising_Handle;
                    param.peer_device_address_type = context->role_info.peripheral.peer_device_address_type;
                    memcpy(param.peer_device_address, context->role_info.peripheral.peer_device_address, sizeof(param.peer_device_address));
                    param.local_device_address_type = context->local_device_address_type;
                    memcpy(param.local_device_address, context->local_device_address, sizeof(param.local_device_address));
                    gap_call_events_handler(GAP_EVT_PERIPHERAL_CONNECTED, &param);
                }
            }
            else {
                // because the advertising duration or the maximum number of extended advertising events has been reached.
                fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_IDLE);
            }
        }
    }
}

static void gap_peripheral_state_modes_exiting_ind_hci_command_can_send_now(gap_role_context_t *context, void *param)
{
    hci_cmd_packet_t *cmd_packet = NULL;

    if(context->role_info.peripheral.state_context.modes_entering.sending_code == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
        HCI_LE_Set_Extended_Advertising_Enable_t *cmd_param = NULL;

        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Enable;
        cmd_param->Enable = 0;  // disable
        cmd_param->Num_Sets = 1;
        cmd_param->Sets[0].Advertising_Handle = context->role_info.peripheral.Advertising_Handle;
        cmd_param->Sets[0].Duration = 0;
        cmd_param->Sets[0].Max_Extended_Advertising_Events = 0;
        hci_cmd_packet_send(cmd_packet);
    }
}

static void gap_peripheral_state_modes_exiting_ind_hci_event_packet_received(gap_role_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param)
{
    if(gap_peripheral_ind_param->event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
        HCI_Command_Complete_t *HCI_Command_Complete = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_Command_Complete;

        if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
            if(!HCI_Command_Complete->Return_Parameters.HCI_LE_Set_Extended_Advertising_Enable_Return.Status) {
                gap_evt_peripheral_modes_exit_finished_param_t param = {0};

                fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_IDLE);
                fsm_indication(&gap_context.fsm, GAP_IND_PERIPHERAL_MODES_EXITED, NULL);
                DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED\n");
                param.Advertising_Handle = context->role_info.peripheral.Advertising_Handle;
                gap_call_events_handler(GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED, &param);
            }
        }
    }
}

static void gap_peripheral_state_connected_ind_hci_event_packet_received(gap_role_context_t *context, gap_peripheral_ind_hci_event_packet_received_param_t *gap_peripheral_ind_param)
{
    if(gap_peripheral_ind_param->event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
        HCI_Disconnection_Complete_t *HCI_Disconnection_Complete = &gap_peripheral_ind_param->event_packet->Event_Parameter.HCI_Disconnection_Complete;

        if(context->role_info.peripheral.Connection_Handle == HCI_Disconnection_Complete->Connection_Handle) {
            if(!HCI_Disconnection_Complete->Status) {
                fsm_state_change(&context->fsm, GAP_PERIPHERAL_STATE_IDLE);
            }
        }
    }
}

static void gap_peripheral_fsm_other_handle(void *context, void *param)
{
    DBG_EPRINTF("unknow state!!!\n");
}

static void gap_hci_events_handler(uint16_t event_id, void *param)
{
    DBG_IPRINTF("gap_hci_events_handler: event_id=%x\n", event_id);
    if(event_id == HCI_EVT_OPENED) {
        fsm_indication(&gap_context.fsm, GAP_IND_HCI_EVT_OPENED, NULL);
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        gap_ind_hci_event_packet_received_param_t gap_ind_param = {0};
        gap_peripheral_ind_hci_event_packet_received_param_t gap_peripheral_ind_param = {0};

        gap_ind_param.event_packet = param;
        fsm_indication(&gap_context.fsm, GAP_IND_HCI_EVENT_PACKET_RECEIVED, &gap_ind_param);
        gap_peripheral_ind_param.event_packet = param;
        for(uint8_t i = 0; i < MAX_NUM_GAP_ROLE; i++) {
            if(gap_context.role_context[i].is_valid) {
                fsm_indication(&gap_context.role_context[i].fsm, GAP_PERIPHERAL_IND_HCI_EVENT_PACKET_RECEIVED, &gap_peripheral_ind_param);
            }
        }
    }
}

static void gap_service_add(void)
{
    attribute_value_access_t access = {0};

    gatt_permary_service_define(UUID16_GENERIC_ACCESS_SERVICE);
    access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
    access.u.by_addr.len = device_name_len;
    access.u.by_addr.addr = Device_Name;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_DEVICE_NAME, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
    access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
    access.u.by_addr.len = sizeof(Appearance);
    access.u.by_addr.addr = Appearance;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_APPEARANCE, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
    access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
    access.u.by_addr.len = sizeof(peripheral_preferred_connection_parameters);
    access.u.by_addr.addr = (uint8_t *)&peripheral_preferred_connection_parameters;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_PERIPHERAL_PREFERRED_CONNECTION_PARAMETERS, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
    access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
    access.u.by_addr.len = sizeof(Central_Address_Resolution);
    access.u.by_addr.addr = &Central_Address_Resolution;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_CENTRAL_ADDRESS_RESOLUTION, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
    access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
    access.u.by_addr.len = sizeof(Resolvable_Private_Address_Only);
    access.u.by_addr.addr = &Resolvable_Private_Address_Only;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_RESOLVABLE_PRIVATE_ADDRESS_ONLY, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
    access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
    access.u.by_addr.len = sizeof(Encrypted_Data_Key_Material);
    access.u.by_addr.addr = (uint8_t *)&Encrypted_Data_Key_Material;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_ENCRYPTED_DATA_KEY_MATERIAL, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
    access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
    access.u.by_addr.len = sizeof(LE_GATT_Security_Levels);
    access.u.by_addr.addr = (uint8_t *)&LE_GATT_Security_Levels;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_LE_GATT_SECURITY_LEVELS, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
}

void gap_peripheral_modes_enter(uint8_t gap_role_handle, gap_peripheral_modes_t *peripheral_modes, uint8_t *Device_Name, uint8_t Own_Address_Type, uint8_t *Random_Address)
{
	gap_role_context_t *role_context = gap_role_context_get_by_handle(gap_role_handle);
    gap_ind_peripheral_modes_enter_param_t gap_ind_param = {0};
    uint8_t i = 0;

    if(role_context) {
        while(Device_Name[i]) i++;
        if(i <= MAX_SIZE_GAP_DEVICE_NAME) {
            memcpy(gap_ind_param.Device_Name, Device_Name, i);
            gap_ind_param.device_name_len = i;
            gap_ind_param.role_context = role_context;
            memcpy(&gap_ind_param.peripheral_modes, peripheral_modes, sizeof(gap_ind_param.peripheral_modes));
            gap_ind_param.Own_Address_Type = Own_Address_Type;
            if(Random_Address) {
                memcpy(gap_ind_param.Random_Address, Random_Address, sizeof(gap_ind_param.Random_Address));
            }
            fsm_indication(&gap_context.fsm, GAP_IND_PERIPHERAL_MODES_ENTER, &gap_ind_param);
        }
        else {
            DBG_WPRINTF("sizeof(Device_Name) = %d > MAX_SIZE_GAP_DEVICE_NAME = %x\n", i, MAX_SIZE_GAP_DEVICE_NAME);
        }
    }
}

void gap_peripheral_modes_exit(uint8_t gap_role_handle)
{
	gap_role_context_t *role_context = gap_role_context_get_by_handle(gap_role_handle);
    gap_ind_peripheral_modes_exit_param_t gap_ind_param = {0};
    
    if(role_context) {
        gap_ind_param.role_context = role_context;
        fsm_indication(&role_context->fsm, GAP_IND_PERIPHERAL_MODES_EXIT, &gap_ind_param);
    }
}

uint8_t gap_role_create(gap_role_t role, uint8_t *gap_role_handle)
{
	gap_role_context_t *role_context = NULL;
	uint8_t role_index = 0;

	role_context = gap_empty_role_context_get(&role_index);
	if(!role_context) {
		return false;
	}
	*gap_role_handle = role_index;
    switch(role) {
    case GAP_PERIPHERAL_ROLE:
		role_context->role = role;
        role_context->role_handle = role_index;
        role_context->role_info.peripheral.Advertising_Handle = role_index;
        fsm_init(&role_context->fsm, gap_peripheral_fsm_table, sizeof(gap_peripheral_fsm_table)/sizeof(gap_peripheral_fsm_table[0]), GAP_PERIPHERAL_STATE_IDLE, gap_peripheral_fsm_other_handle, role_context);
		break;
    default:
        break;
    }
    return true;
}

uint8_t gap_events_handler_register(gap_events_handler_node_t *handler_node)
{
    if(!add_node_to_tail(&gap_context.events_handler_list, (node_t *)handler_node)) {
        return false;
    }
    return true;
}

uint8_t gap_events_handler_unregister(gap_events_handler_node_t *handler_node)
{
    if(!remove_node_form_list(&gap_context.events_handler_list, (node_t *)handler_node)) {
        return false;
    }
    return true;
}

void gap_init(void)
{
    fsm_init(&gap_context.fsm, gap_fsm_table, sizeof(gap_fsm_table)/sizeof(gap_fsm_table[0]), GAP_STATE_IDLE, (void *)gap_fsm_other_handle, &gap_context);
    gap_context.hci_events_handler_node.handle = gap_hci_events_handler;
    hci_events_handler_register(&gap_context.hci_events_handler_node);
    gap_service_add();
}
