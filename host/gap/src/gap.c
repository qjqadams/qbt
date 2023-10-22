#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gap_common.h"
#include "hci_ui.h"
#include "gatt_ui.h"

#define MAX_NUM_GAP_ROLE  (2)

typedef enum gap_broadcaster_state_e {
    GAP_BROADCASTER_IDLE,
} gap_broadcaster_state_t;

typedef enum gap_peripheral_state_e {
    GAP_PERIPHERAL_IDLE,
    GAP_PERIPHERAL_WAITING_TO_SEND_ADV_PARAM,
    GAP_PERIPHERAL_WAITING_TO_SEND_ADV_DATA,
    GAP_PERIPHERAL_WAITING_TO_ENABLE_ADV,
    GAP_PERIPHERAL_WAITING_CMD_COMPLETED,
    GAP_PERIPHERAL_ADVERTISING,
    GAP_PERIPHERAL_WAITING_TO_DISABLE_ADV,
    GAP_PERIPHERAL_ACL_CONNECTED,
} gap_peripheral_state_t;

typedef enum gap_peripheral_procedure_e {
    GAP_PERIPHERAL_PROCEDURE_NULL,
    GAP_PERIPHERAL_PROCEDURE_MODES_ENTER,
    GAP_PERIPHERAL_PROCEDURE_MODES_EXIT,
    GAP_PERIPHERAL_PROCEDURE_CONNECTION_PARAMETER_UPDATE,
} gap_peripheral_procedure_t;

typedef enum gap_ind_e {
    GAP_PERIPHERAL_MODES_ENTER_IND,
    GAP_GENERAL_DISCOVERABLE_MODE_ENTER_IND,
    GAP_HCI_CMD_CAN_SEND_NOW_IND,
    GAP_HCI_CMD_COMPLETE_EVENT_RECEIVED_IND,
    GAP_PERIPHERAL_MODES_EXIT_IND,
    HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_RECEIVED_IND,
    HCI_DISCONNECTION_COMPLETE_RECEIVED_IND,
} gap_ind_t;

typedef void (*gap_mode_fsm_t)(void *role_info);

typedef struct gap_broadcaster_role_info_s {
} gap_broadcaster_role_info_t;

typedef struct gap_observer_role_info_s {
} gap_observer_role_info_t;

typedef struct gap_peripheral_role_info_s {
    uint8_t Advertising_Handle;
    gap_peripheral_procedure_t ingoning_procedure;
    uint8_t name[16];
    uint16_t Connection_Handle;
    gap_peripheral_modes_t modes;
    gap_peripheral_state_t state;
    gap_ind_t indication;
    void *param;
    hci_cmd_notification_node_t notification_node;
} gap_peripheral_role_info_t;

typedef struct gap_central_role_info_s {
} gap_central_role_info_t;

typedef union gap_role_info_u{
    gap_broadcaster_role_info_t broadcaster;
    gap_observer_role_info_t observer;
    gap_peripheral_role_info_t peripheral;
    gap_central_role_info_t central;
} gap_role_info_t;

typedef struct gap_role_info_container_s {
	uint8_t is_valid;
    gap_role_t role;
    gap_role_info_t role_info;
} gap_role_info_container_t;

typedef struct gap_context_s {
    gap_role_info_container_t role_info_container[MAX_NUM_GAP_ROLE];
    hci_events_handler_node_t hci_handler_node;
    node_t *handler_list;
} gap_context_t;
static gap_context_t gap_context = {0};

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

static void gap_peripheral_mode_fsm(gap_peripheral_role_info_t *peripheral_info);

static gap_role_info_container_t *gap_role_info_container_get_by_handle(uint8_t gap_role_handle)
{
    if((gap_role_handle < MAX_NUM_GAP_ROLE) && (gap_context.role_info_container[gap_role_handle].is_valid)) {
        return &gap_context.role_info_container[gap_role_handle];
    }
    return NULL;
}

#if 0
static void gap_role_info_container_remove_by_handle(uint8_t gap_role_handle)
{
    if(gap_role_handle < MAX_NUM_GAP_ROLE && gap_context.role_info_container[gap_role_handle].is_valid) {
        gap_context.role_info_container[gap_role_handle].is_valid = false;
    }
}
#endif

static gap_role_info_container_t *gap_empty_role_info_container_get(uint8_t *role_index)
{
    uint8_t i = 0;

	for(; i < MAX_NUM_GAP_ROLE; i++) {
		if(!gap_context.role_info_container[i].is_valid) {
			gap_context.role_info_container[i].is_valid = true;
			*role_index = i;
			return &gap_context.role_info_container[i];
		}
	}
	return NULL;
}

static void gap_call_events_handler(uint8_t event_id, void *param)
{
    node_t *node_tmp = gap_context.handler_list;
    gap_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (gap_handler_node_t *)node_tmp;
        DBG_IPRINTF("gap_call_events_handler\n");
        handler_node->handle(event_id, param);
        node_tmp = node_tmp->next;
    }
}

static void gap_peripheral_hci_can_send_notification_cb(void *param)
{
    gap_peripheral_role_info_t *peripheral_info = param;
    
    peripheral_info->indication = GAP_HCI_CMD_CAN_SEND_NOW_IND;
    peripheral_info->param = NULL;
    gap_peripheral_mode_fsm(peripheral_info);
}

static void gap_peripheral_mode_fsm(gap_peripheral_role_info_t *peripheral_info)
{
    hci_cmd_packet_t *cmd_packet = NULL;

    DBG_IPRINTF("gap_peripheral_mode_fsm: state=%x indication=%x\n", peripheral_info->state, peripheral_info->indication);
    if((peripheral_info->state == GAP_PERIPHERAL_IDLE) 
        && (peripheral_info->indication == GAP_PERIPHERAL_MODES_ENTER_IND)) {
        // change state
        peripheral_info->state = GAP_PERIPHERAL_WAITING_TO_SEND_ADV_PARAM;
        peripheral_info->notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
        peripheral_info->notification_node.param = peripheral_info;
        hci_cmd_can_send_notification_add(&peripheral_info->notification_node);
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_WAITING_TO_SEND_ADV_PARAM) 
        && (peripheral_info->indication == GAP_HCI_CMD_CAN_SEND_NOW_IND)) {
        HCI_LE_Set_Extended_Advertising_Parameters_v1_t *cmd_param = NULL;

        // change state
        peripheral_info->state = GAP_PERIPHERAL_WAITING_CMD_COMPLETED;
        // send adv param
        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Parameters_v2_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Parameters_v1;
        cmd_param->Advertising_Handle = peripheral_info->Advertising_Handle;
        // only Extended Advertising
        if(peripheral_info->modes.connection_mode == GAP_NON_CONNECTABLE_MODE) {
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
    else if((peripheral_info->state == GAP_PERIPHERAL_WAITING_CMD_COMPLETED) 
        && (peripheral_info->indication == GAP_HCI_CMD_COMPLETE_EVENT_RECEIVED_IND)) {
        HCI_Command_Complete_t *HCI_Command_Complete = peripheral_info->param;

        if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE) {
            // change state
            peripheral_info->state = GAP_PERIPHERAL_WAITING_TO_SEND_ADV_DATA;
            peripheral_info->notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
            peripheral_info->notification_node.param = peripheral_info;
            hci_cmd_can_send_notification_add(&peripheral_info->notification_node);
        }
        else if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE) {
            // change state
            peripheral_info->state = GAP_PERIPHERAL_WAITING_TO_ENABLE_ADV;
            peripheral_info->notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
            peripheral_info->notification_node.param = peripheral_info;
            hci_cmd_can_send_notification_add(&peripheral_info->notification_node);
        }
        else if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
            // change state
            if(peripheral_info->ingoning_procedure == GAP_PERIPHERAL_PROCEDURE_MODES_ENTER) {
                gap_peripheral_modes_enter_finished_param_t param = {0};

                DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED\n");
                peripheral_info->state = GAP_PERIPHERAL_ADVERTISING;
                peripheral_info->ingoning_procedure = GAP_PERIPHERAL_PROCEDURE_NULL;
                param.Advertising_Handle = peripheral_info->Advertising_Handle;
                memcpy(&param.modes, &peripheral_info->modes, sizeof(param.modes));
                gap_call_events_handler(GAP_EVT_PERIPHERAL_MODES_ENTER_FINISHED, &param);
            }
            else if(peripheral_info->ingoning_procedure == GAP_PERIPHERAL_PROCEDURE_MODES_EXIT) {
                gap_peripheral_modes_exit_finished_param_t param = {0};

                DBG_IPRINTF("GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED\n");
                peripheral_info->state = GAP_PERIPHERAL_IDLE;
                peripheral_info->ingoning_procedure = GAP_PERIPHERAL_PROCEDURE_NULL;
                param.Advertising_Handle = peripheral_info->Advertising_Handle;
                gap_call_events_handler(GAP_EVT_PERIPHERAL_MODES_EXIT_FINISHED, &param);
            }
            else {
                DBG_WPRINTF("gap_peripheral_mode_fsm: unknow ingoning_procedure=0x%x\n", peripheral_info->ingoning_procedure);
            }
        }
        else {
            DBG_WPRINTF("gap_peripheral_mode_fsm: unkown Command_Opcode=0x%x\n", HCI_Command_Complete->Command_Opcode);
        }
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_WAITING_TO_SEND_ADV_DATA) 
        && (peripheral_info->indication == GAP_HCI_CMD_CAN_SEND_NOW_IND)) {
        HCI_LE_Set_Extended_Advertising_Data_t *cmd_param = NULL;
        uint8_t i = 0;

        DBG_IPRINTF("send adv data\n");
        // change state
        peripheral_info->state = GAP_PERIPHERAL_WAITING_CMD_COMPLETED;
        // send adv data
        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE;
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Data;
        cmd_param->Advertising_Handle = peripheral_info->Advertising_Handle;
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
        if(peripheral_info->modes.discovery_mode == GAP_NON_DISCOVERABLE_MODE) {
            cmd_param->Advertising_Data[2] &= 0x0C;
        }
        else if(peripheral_info->modes.discovery_mode == GAP_LIMITED_DISCOVERABLE_MODE){
            cmd_param->Advertising_Data[2] &= 0x0C;
            cmd_param->Advertising_Data[2] |= 0x01;
        }
        else if(peripheral_info->modes.discovery_mode == GAP_GENERAL_DISCOVERABLE_MODE) {
            cmd_param->Advertising_Data[2] &= 0x0C;
            cmd_param->Advertising_Data[2] |= 0x02;
        }
        else{
            DBG_WPRINTF("gap_peripheral_mode_fsm: unknow discovery_mode=0x%x\n", peripheral_info->modes.discovery_mode);
        }
        // Complete local name
        while(peripheral_info->name[i]) i++; 
        cmd_param->Advertising_Data[3] = i+1;  // L
        cmd_param->Advertising_Data[4] = 0x9;  // T=Complete local name
        memcpy(&cmd_param->Advertising_Data[5], peripheral_info->name, i);
        DBG_IPRINTF("gap_peripheral_mode_fsm: Advertising name=%s %s i=0x%x\n", &cmd_param->Advertising_Data[5], peripheral_info->name, i);
        
        cmd_param->Advertising_Data_Length = 0x2+1 + i+1+1;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Data_t) - 1 + cmd_param->Advertising_Data_Length;
        hci_cmd_packet_send(cmd_packet);
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_WAITING_TO_ENABLE_ADV) 
        && (peripheral_info->indication == GAP_HCI_CMD_CAN_SEND_NOW_IND)) {
        HCI_LE_Set_Extended_Advertising_Enable_t *cmd_param = NULL;
        DBG_IPRINTF("enable adv\n");
        // change state
        peripheral_info->state = GAP_PERIPHERAL_WAITING_CMD_COMPLETED;
        // enable adv
        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Enable;
        cmd_param->Enable = 1;  // enable
        cmd_param->Num_Sets = 1;
        cmd_param->Sets[0].Advertising_Handle = peripheral_info->Advertising_Handle;
        cmd_param->Sets[0].Duration = 0;
        cmd_param->Sets[0].Max_Extended_Advertising_Events = 0;
        hci_cmd_packet_send(cmd_packet);
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_ADVERTISING) 
        && (peripheral_info->indication == GAP_PERIPHERAL_MODES_EXIT_IND)) {
        // change state
        peripheral_info->state = GAP_PERIPHERAL_WAITING_TO_DISABLE_ADV;
        peripheral_info->notification_node.cb = gap_peripheral_hci_can_send_notification_cb;
        peripheral_info->notification_node.param = peripheral_info;
        hci_cmd_can_send_notification_add(&peripheral_info->notification_node);
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_WAITING_TO_DISABLE_ADV) 
        && (peripheral_info->indication == GAP_HCI_CMD_CAN_SEND_NOW_IND)) {
        HCI_LE_Set_Extended_Advertising_Enable_t *cmd_param = NULL;
        DBG_IPRINTF("disable adv\n");
        // change state
        peripheral_info->state = GAP_PERIPHERAL_WAITING_CMD_COMPLETED;
        // enable adv
        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Enable;
        cmd_param->Enable = 0;  // disable
        cmd_param->Num_Sets = 1;
        cmd_param->Sets[0].Advertising_Handle = peripheral_info->Advertising_Handle;
        cmd_param->Sets[0].Duration = 0;
        cmd_param->Sets[0].Max_Extended_Advertising_Events = 0;
        hci_cmd_packet_send(cmd_packet);
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_ADVERTISING)
        && (peripheral_info->indication == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_RECEIVED_IND)) {
        HCI_LE_Enhanced_Connection_Complete_v1_t *HCI_LE_Enhanced_Connection_Complete_v1 = peripheral_info->param;
        
        peripheral_info->state = GAP_PERIPHERAL_ACL_CONNECTED;
        peripheral_info->ingoning_procedure = GAP_PERIPHERAL_PROCEDURE_NULL;
        peripheral_info->Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v1->Connection_Handle;
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_ACL_CONNECTED)
        && (peripheral_info->indication == HCI_DISCONNECTION_COMPLETE_RECEIVED_IND)) {
        peripheral_info->state = GAP_PERIPHERAL_IDLE;
        DBG_IPRINTF("HCI_DISCONNECTION_COMPLETE_RECEIVED_IND: state=0x%x ingoning_procedure=0x%x\n", peripheral_info->state, peripheral_info->ingoning_procedure);
        // TODO: check ingoning_procedure
    }
    else {
        DBG_WPRINTF("gap_peripheral_mode_fsm: unkonw state=%x and indication%x\n", peripheral_info->state, peripheral_info->indication);
    }
}

uint8_t gap_peripheral_modes_enter(uint8_t gap_role_handle, gap_peripheral_modes_t *peripheral_modes, uint8_t *name)
{
	gap_role_info_container_t *role_info_container = NULL;
    uint8_t i = 0;

    role_info_container = gap_role_info_container_get_by_handle(gap_role_handle);
    if(role_info_container && (role_info_container->role == GAP_PERIPHERAL_ROLE)
        && (role_info_container->role_info.peripheral.state == GAP_PERIPHERAL_IDLE)
        && (!role_info_container->role_info.peripheral.ingoning_procedure)) {
        while(name[i]) i++;
        if(i > sizeof(role_info_container->role_info.peripheral.name)) {
            DBG_WPRINTF("gap_peripheral_modes_enter: The name=%s should be less than 0x%x in length\n", name, sizeof(role_info_container->role_info.peripheral.name));
            return false;
        }
        memcpy(role_info_container->role_info.peripheral.name, name, i);
        DBG_IPRINTF("gap_peripheral_modes_enter: name=%s\n", role_info_container->role_info.peripheral.name);
        role_info_container->role_info.peripheral.ingoning_procedure = GAP_PERIPHERAL_PROCEDURE_MODES_ENTER;
        memcpy(&role_info_container->role_info.peripheral.modes, peripheral_modes, sizeof(gap_peripheral_modes_t));
        role_info_container->role_info.peripheral.indication = GAP_PERIPHERAL_MODES_ENTER_IND;
        role_info_container->role_info.peripheral.param = NULL;
        gap_peripheral_mode_fsm(&role_info_container->role_info.peripheral);
    }
    else {
        return false;
    }
    return true;
}

uint8_t gap_peripheral_modes_exit(uint8_t gap_role_handle)
{
	gap_role_info_container_t *role_info_container = NULL;

    role_info_container = gap_role_info_container_get_by_handle(gap_role_handle);
    if(role_info_container && (role_info_container->role == GAP_PERIPHERAL_ROLE)
        && (role_info_container->role_info.peripheral.state != GAP_PERIPHERAL_IDLE)
        && (!role_info_container->role_info.peripheral.ingoning_procedure)) {
        role_info_container->role_info.peripheral.ingoning_procedure = GAP_PERIPHERAL_PROCEDURE_MODES_EXIT;
        role_info_container->role_info.peripheral.indication = GAP_PERIPHERAL_MODES_EXIT_IND;
        role_info_container->role_info.peripheral.param = NULL;
        gap_peripheral_mode_fsm(&role_info_container->role_info.peripheral);
    }
    else {
        return false;
    }
    return true;
}

static void gap_hci_events_handler(uint16_t event_id, void *param)
{
    DBG_IPRINTF("gap_hci_events_handler: event_id=%x\n", event_id);
    if(event_id == HCI_EVT_OPENED) {
        gap_call_events_handler(GAP_EVT_OPENED, NULL);
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        hci_event_packet_t *event_packet = param;

        if(event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
            switch(event_packet->Event_Parameter.HCI_Command_Complete.Command_Opcode) {
            case HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE:
            case HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE:
            case HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE:{
                gap_role_info_container_t *role_info_container = NULL;
                uint8_t i = 0;

                role_info_container = gap_context.role_info_container;
                DBG_IPRINTF("HCI_COMMAND_COMPLETE_EVENT_CODE: status=%x\n", event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_Reset_Return.Status);
                // find fsm
                for(; i < MAX_NUM_GAP_ROLE; i++) {
                    if(role_info_container[i].is_valid) {
                        if((role_info_container[i].role == GAP_PERIPHERAL_ROLE) && role_info_container[i].role_info.peripheral.ingoning_procedure) {
                            role_info_container[i].role_info.peripheral.indication = GAP_HCI_CMD_COMPLETE_EVENT_RECEIVED_IND;
                            role_info_container[i].role_info.peripheral.param = &event_packet->Event_Parameter.HCI_Command_Complete;
                            gap_peripheral_mode_fsm(&role_info_container[i].role_info.peripheral);
                        }
                    }
                }
                break;
            }
            default:
                break;
            }
        }
        else if(event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
            gap_role_info_container_t *role_info_container = NULL;
            uint8_t i = 0;

            role_info_container = gap_context.role_info_container;
            DBG_IPRINTF("HCI_DISCONNECTION_COMPLETE_EVENT_CODE: Connection_Handle=0x%x Status=0x%x Reason=0x%x\n", event_packet->Event_Parameter.HCI_Disconnection_Complete.Connection_Handle
                , event_packet->Event_Parameter.HCI_Disconnection_Complete.Status, event_packet->Event_Parameter.HCI_Disconnection_Complete.Reason);
            // find fsm
            for(; i < MAX_NUM_GAP_ROLE; i++) {
                if(role_info_container[i].is_valid) {
                    if((role_info_container[i].role == GAP_PERIPHERAL_ROLE)
                        && (role_info_container[i].role_info.peripheral.state == GAP_PERIPHERAL_ACL_CONNECTED)) {
                        role_info_container[i].role_info.peripheral.indication = HCI_DISCONNECTION_COMPLETE_RECEIVED_IND;
                        role_info_container[i].role_info.peripheral.param = &event_packet->Event_Parameter.HCI_Disconnection_Complete;
                        gap_peripheral_mode_fsm(&role_info_container[i].role_info.peripheral);
                    }
                }
            }
        }
        else if(event_packet->header.Event_Code == HCI_META_EVENT_CODE) {
            if(event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE) {
                gap_role_info_container_t *role_info_container = NULL;
                uint8_t i = 0;

                role_info_container = gap_context.role_info_container;
                DBG_IPRINTF("HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE: Connection_Handle=%x\n", event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Connection_Handle);
                // find fsm
                for(; i < MAX_NUM_GAP_ROLE; i++) {
                    if(role_info_container[i].is_valid) {
                        if((role_info_container[i].role == GAP_PERIPHERAL_ROLE) && !role_info_container[i].role_info.peripheral.ingoning_procedure
                            && (role_info_container[i].role_info.peripheral.state == GAP_PERIPHERAL_ADVERTISING)) {
                            role_info_container[i].role_info.peripheral.indication = HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_RECEIVED_IND;
                            role_info_container[i].role_info.peripheral.param = &event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1;
                            gap_peripheral_mode_fsm(&role_info_container[i].role_info.peripheral);
                        }
                    }
                }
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

void gap_init(void)
{
    gap_context.hci_handler_node.handle = gap_hci_events_handler;
    hci_events_handler_register(&gap_context.hci_handler_node);
    gap_service_add();
}

uint8_t gap_events_handler_register(gap_handler_node_t *handler_node)
{
    if(!add_node_to_tail(&gap_context.handler_list, (node_t *)handler_node)) {
        return false;
    }
    return true;
}

uint8_t gap_events_handler_unregister(gap_handler_node_t *handler_node)
{
    if(!remove_node_form_list(&gap_context.handler_list, (node_t *)handler_node)) {
        return false;
    }
    return true;
}

uint8_t gap_role_create(gap_role_t role, uint8_t *gap_role_handle)
{
	gap_role_info_container_t *role_info_container = NULL;
	uint8_t role_index = 0;

	role_info_container = gap_empty_role_info_container_get(&role_index);
	if(!role_info_container) {
		return false;
	}
	*gap_role_handle = role_index;
    switch(role) {
    case GAP_PERIPHERAL_ROLE:
		role_info_container->role = role;
        role_info_container->role_info.peripheral.Advertising_Handle = role_index;
		break;
    default:
        break;
    }
    return true;
}

uint8_t gap_role_delete(uint8_t gap_role_handle)
{
    // TODO: exit advertising and free gap_peripheral_role_info_t
    return true;
}
