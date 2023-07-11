#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gap_common.h"
#include "hci_ui.h"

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
} gap_peripheral_state_t;

typedef enum gap_ind_e {
    GAP_UNDIRECTED_CONNECTABLE_MODE_ENTER_IND,
    GAP_GENERAL_DISCOVERABLE_MODE_ENTER_IND,
    GAP_HCI_CMD_CAN_SEND_NOW_IND,
    GAP_HCI_CMD_COMPLETE_EVENT_RECEIVED_IND,
} gap_ind_t;

typedef void (*gap_mode_fsm_t)(void *role_info);

typedef struct gap_broadcaster_role_info_s {
    uint8_t Advertising_Handle;
    uint16_t modes;
    gap_broadcaster_state_t state;
    gap_ind_t indication;
    gap_mode_fsm_t mode_fsm;
    void *param;
    hci_cmd_notification_node_t notification_node;
} gap_broadcaster_role_info_t;

typedef struct gap_observer_role_info_s {
} gap_observer_role_info_t;

typedef struct gap_peripheral_role_info_s {
    uint8_t Advertising_Handle;
    uint16_t modes;
    gap_peripheral_state_t state;
    gap_ind_t indication;
    gap_mode_fsm_t mode_fsm;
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
    hci_handler_node_t hci_handler_node;
    node_t *handler_list;
} gap_context_t;
static gap_context_t gap_context = {0};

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

static void gap_call_event_handler(uint8_t event_id, void *param)
{
    node_t *node_tmp = gap_context.handler_list;
    gap_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (gap_handler_node_t *)node_tmp;
        DBG_IPRINTF("gap_call_event_handler\n");
        handler_node->handle(event_id, param);
        node_tmp = node_tmp->next;
    }
}

static void gap_peripheral_hci_can_send_notification_cb(void *param)
{
    gap_peripheral_role_info_t *peripheral_info = param;
    
    peripheral_info->indication = GAP_HCI_CMD_CAN_SEND_NOW_IND;
    peripheral_info->mode_fsm(peripheral_info);
}

void gap_undirected_connectable_mode_fsm(gap_peripheral_role_info_t *peripheral_info)
{
    hci_cmd_packet_t *cmd_packet = NULL;

    DBG_IPRINTF("gap_undirected_connectable_mode_fsm: state=%x indication=%x\n", peripheral_info->state, peripheral_info->indication);
    if((peripheral_info->state == GAP_PERIPHERAL_IDLE) 
        && (peripheral_info->indication == GAP_UNDIRECTED_CONNECTABLE_MODE_ENTER_IND)) {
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
        cmd_param->Advertising_Event_Properties = 0x1;  // externded Connectable advertising
        cmd_param->Primary_Advertising_Interval_Min[0] = 0x000032 & 0xFF;
        cmd_param->Primary_Advertising_Interval_Min[1] = (0x000032 >> 8) & 0xFF;
        cmd_param->Primary_Advertising_Interval_Min[2] = (0x000032 >> 16) & 0xFF;
        cmd_param->Primary_Advertising_Interval_Max[0] = 0x000032 & 0xFF;
        cmd_param->Primary_Advertising_Interval_Max[1] = (0x000032 >> 8) & 0xFF;
        cmd_param->Primary_Advertising_Interval_Max[2] = (0x000032 >> 16) & 0xFF;
        cmd_param->Primary_Advertising_Channel_Map = 0x7;
        cmd_param->Own_Address_Type = 0;  // public
        // cmd_param->Peer_Address_Type;
        // cmd_param->Peer_Address[6];
        cmd_param->Advertising_Filter_Policy = 0;  // Filter_Policy0
        cmd_param->Advertising_TX_Power = 0;
        cmd_param->Primary_Advertising_PHY = 1;  // PHY_LE_1M
        cmd_param->Secondary_Advertising_Max_Skip = 0;
        cmd_param->Secondary_Advertising_PHY = 2;  // PHY_LE_2M
        cmd_param->Advertising_SID = 1;
        cmd_param->Scan_Request_Notification_Enable = false;
        hci_cmd_packet_send(cmd_packet, sizeof(cmd_packet->header)+sizeof(HCI_LE_Set_Extended_Advertising_Parameters_v2_t));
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
            peripheral_info->state = GAP_PERIPHERAL_ADVERTISING;
            peripheral_info->modes |= GAP_UNDIRECTED_CONNECTABLE_MODE;
            DBG_IPRINTF("Enter GAP_UNDIRECTED_CONNECTABLE_MODE\n");
        }
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_WAITING_TO_SEND_ADV_DATA) 
        && (peripheral_info->indication == GAP_HCI_CMD_CAN_SEND_NOW_IND)) {
        HCI_LE_Set_Extended_Advertising_Data_t *cmd_param = NULL;
        DBG_IPRINTF("send adv data\n");
        // change state
        peripheral_info->state = GAP_PERIPHERAL_WAITING_CMD_COMPLETED;
        // send adv data
        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Data_t);
        cmd_param = &cmd_packet->Parameter.HCI_LE_Set_Extended_Advertising_Data;
        cmd_param->Advertising_Handle = peripheral_info->Advertising_Handle;
        cmd_param->Operation = 0x3;
        cmd_param->Fragment_Preference = 0;
        cmd_param->Advertising_Data[0] = 0x2;  // L
        cmd_param->Advertising_Data[1] = 0x01;  // T=flag
        cmd_param->Advertising_Data[2] = 0x1;
        // cmd_param->Advertising_Data[3] = 0x4;  // L
        // cmd_param->Advertising_Data[4] = 0x9;  // T=Complete local name
        // cmd_param->Advertising_Data[5] = 'q';
        // cmd_param->Advertising_Data[6] = 'j';
        // cmd_param->Advertising_Data[7] = 'q';
        cmd_param->Advertising_Data_Length = 3;
        hci_cmd_packet_send(cmd_packet, sizeof(cmd_packet->header)+sizeof(HCI_LE_Set_Extended_Advertising_Data_t)+cmd_param->Advertising_Data_Length-1);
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
        hci_cmd_packet_send(cmd_packet, sizeof(cmd_packet->header)+sizeof(HCI_LE_Set_Extended_Advertising_Enable_t));
    }
    else if((peripheral_info->state == GAP_PERIPHERAL_ADVERTISING) 
        && (peripheral_info->indication == GAP_GENERAL_DISCOVERABLE_MODE_ENTER_IND)) {

    }
    else {
        DBG_WPRINTF("gap_undirected_connectable_mode_fsm: unkonw state=%x and indication%x\n", peripheral_info->state, peripheral_info->indication);
    }

}

uint8_t gap_undirected_connectable_mode_enter(uint8_t gap_role_handle, gap_mode_fsm_t mode)
{
	gap_role_info_container_t *role_info_container = NULL;

    role_info_container = gap_role_info_container_get_by_handle(gap_role_handle);
    if(role_info_container && (role_info_container->role == GAP_PERIPHERAL_ROLE)
        && !role_info_container->role_info.peripheral.mode_fsm
        && (role_info_container->role_info.peripheral.state == GAP_PERIPHERAL_IDLE)) {
            role_info_container->role_info.peripheral.mode_fsm = (gap_mode_fsm_t)gap_undirected_connectable_mode_fsm;
            role_info_container->role_info.peripheral.indication = GAP_UNDIRECTED_CONNECTABLE_MODE_ENTER_IND;
            role_info_container->role_info.peripheral.param = NULL;
            role_info_container->role_info.peripheral.mode_fsm(&role_info_container->role_info.peripheral);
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
        gap_call_event_handler(GAP_EVT_OPENED, NULL);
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
                        if((role_info_container[i].role == GAP_PERIPHERAL_ROLE) && role_info_container[i].role_info.peripheral.mode_fsm) {
                            role_info_container[i].role_info.peripheral.indication = GAP_HCI_CMD_COMPLETE_EVENT_RECEIVED_IND;
                            role_info_container[i].role_info.peripheral.param = &event_packet->Event_Parameter.HCI_Command_Complete;
                            role_info_container[i].role_info.peripheral.mode_fsm(&role_info_container[i].role_info.peripheral);
                        }
                        else if((role_info_container[i].role == GAP_BROADCASTER_ROLE) && role_info_container[i].role_info.broadcaster.mode_fsm) {
                            role_info_container[i].role_info.broadcaster.indication = GAP_HCI_CMD_COMPLETE_EVENT_RECEIVED_IND;
                            role_info_container[i].role_info.broadcaster.param = &event_packet->Event_Parameter.HCI_Command_Complete;
                            role_info_container[i].role_info.broadcaster.mode_fsm(&role_info_container[i].role_info.broadcaster);
                        }
                    }
                }
                break;
            }
            default:
                break;
            }
        }
    }
}

void gap_init(void)
{
    gap_context.hci_handler_node.handle = gap_hci_events_handler;
    hci_events_handler_register(&gap_context.hci_handler_node);
}

uint8_t gap_event_handler_register(gap_handler_node_t *handler_node)
{
    if(!add_node_to_tail(&gap_context.handler_list, (node_t *)handler_node)) {
        return false;
    }
    return true;
}

uint8_t gap_event_handler_unregister(gap_handler_node_t *handler_node)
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
    return true;
}
