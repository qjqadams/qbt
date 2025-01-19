#include <string.h>
#include <stdbool.h>
#define DBG_LEVEL  (DBG_LEVEL_WNFO)
#include "debug_log.h"
#include "gap_internal.h"

gap_context_t gap_context = {0};

// =====================================================
// peripheral相关函数
// =====================================================
gap_peripheral_context_t *gap_peripheral_context_get(gap_handle_t peripheral_handle)
{
    gap_peripheral_context_t *context = (gap_peripheral_context_t *)gap_context.peripheral_list;

    while(context) {
        if((gap_handle_t)context == peripheral_handle) {
            return context;
        }
        context = (gap_peripheral_context_t *)context->next;
    }
    DBG_WPRINTF("gap_peripheral_context_get(0x%x) failed!!!\n", peripheral_handle);
    return NULL;
}

gap_peripheral_context_t *gap_peripheral_context_get_by_connection_handle(uint16_t Connection_Handle)
{
    gap_peripheral_context_t *context = (gap_peripheral_context_t *)gap_context.peripheral_list;

    while(context) {
        if(context->Connection_Handle == Connection_Handle) {
            return context;
        }
        context = (gap_peripheral_context_t *)context->next;
    }
    DBG_WPRINTF("gap_peripheral_context_get_by_connection_handle(0x%x) failed!!!\n", Connection_Handle);
    return NULL;
}

gap_peripheral_context_t *gap_peripheral_context_get_by_advertising_handle(uint8_t Advertising_Handle)
{
    gap_peripheral_context_t *context = (gap_peripheral_context_t *)gap_context.peripheral_list;

    while(context) {
        if(context->Advertising_Handle == Advertising_Handle) {
            return context;
        }
        context = (gap_peripheral_context_t *)context->next;
    }
    DBG_WPRINTF("gap_peripheral_context_get_by_advertising_handle(0x%x) failed!!!\n", Advertising_Handle);
    return NULL;
}


// =====================================================
// req相关函数
// =====================================================
void gap_req_completed(gap_req_result_t *result)
{
    gap_req_node_t *req_in_process = gap_context.req_in_process;

    remove_node_form_list(&gap_context.req_list, (node_t *)gap_context.req_in_process);
    gap_context.req_in_process = NULL;
    if(req_in_process->cb) {
        req_in_process->cb(req_in_process->original_param, result);
    }
    gap_try_to_process_next_req();
}

void gap_hci_cmd_sent_cb(hci_event_packet_t *packet, void *original_param)
{
    if(gap_context.req_in_process->id == GAP_REQ_PERIPHERAL_MODES_ENTER) {
        gap_req_peripheral_modes_enter_param_t *modes_enter_param = &gap_context.req_in_process->param.peripheral_modes_enter;
        gap_peripheral_context_t *peripheral_context = gap_peripheral_context_get(modes_enter_param->peripheral_handle);
        if(packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
            HCI_Command_Complete_t *HCI_Command_Complete = &packet->Event_Parameter.HCI_Command_Complete;
            if(HCI_Command_Complete->Return_Parameters.HCI_LE_Return.Status == BT_ERROR_CODE_SUCCESS) {
                if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE) {
                    HCI_LE_Set_Extended_Advertising_Data_t *cmd_param = NULL;
                    uint8_t device_name_len = 0;
                    uint8_t gap_ad_len = 0;
                    uint8_t Flags = 0;
                    // send adv data
                    gap_context.hci_cmd_send_node.original_param = NULL;
                    gap_context.hci_cmd_send_node.cb = gap_hci_cmd_sent_cb;
                    gap_context.hci_cmd_send_node.header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE;
                    cmd_param = &gap_context.req_context.HCI_LE_Set_Extended_Advertising_Data;
                    cmd_param->Advertising_Handle = peripheral_context->Advertising_Handle;
                    cmd_param->Operation = 0x3;
                    cmd_param->Fragment_Preference = 0;
                    // flag
                    // bit  Description
                    // 0    LE Limited Discoverable Mode
                    // 1    LE General Discoverable Mode
                    // 2    BR/EDR Not Supported. Bit 37 of LMP Feature Mask Definitions (Page 0)
                    // 3    Simultaneous LE and BR/EDR to Same Device Capable (Controller). Bit 49 of LMP Feature Mask Definitions (Page 0)
                    // 4    Previously Used
                    // 5..7 Reserved for future use
                    Flags = FLAGS_BR_EDR_NOT_SUPPORTED;
                    if(modes_enter_param->peripheral_modes.discovery_mode == GAP_NON_DISCOVERABLE_MODE) {
                        Flags &= FLAGS_SIMULTANEOUS_LE_AND_BR_EDR | FLAGS_BR_EDR_NOT_SUPPORTED;
                    }
                    else if(modes_enter_param->peripheral_modes.discovery_mode == GAP_LIMITED_DISCOVERABLE_MODE){
                        Flags &= FLAGS_SIMULTANEOUS_LE_AND_BR_EDR | FLAGS_BR_EDR_NOT_SUPPORTED;
                        Flags |= FLAGS_LE_LIMITED_DISCOVERABLE_MODE;
                    }
                    else {
                        //  GAP_GENERAL_DISCOVERABLE_MODE
                        Flags &= FLAGS_SIMULTANEOUS_LE_AND_BR_EDR | FLAGS_BR_EDR_NOT_SUPPORTED;
                        Flags |= FLAGS_LE_GENERAL_DISCOVERABLE_MODE;
                    }
                    gap_ad_len += ltv_flags_build(cmd_param->Advertising_Data + gap_ad_len, Flags);
                    // Complete local name
                    device_name_len = strlen((const char *)modes_enter_param->Device_Name);
                    gap_ad_len += ltv_complete_local_name_build(cmd_param->Advertising_Data + gap_ad_len, modes_enter_param->Device_Name, device_name_len);
                    if(gap_ad_len > GAP_ADVERTISING_DATA_MAX_LEN) {
                        DBG_EPRINTF("gap_ad_len=0x%x GAP_ADVERTISING_DATA_MAX_LEN=0x%x\n", gap_ad_len, GAP_ADVERTISING_DATA_MAX_LEN);
                    }
                    // Data0
                    gap_context.hci_cmd_send_node.Data0 = (uint8_t *)cmd_param;
                    gap_context.hci_cmd_send_node.Data0_Len = sizeof(HCI_LE_Set_Extended_Advertising_Data_t) + gap_ad_len;
                    // Data1，上层传入的AD
                    if(modes_enter_param->Additional_Advertising_Data && ((gap_ad_len + modes_enter_param->Additional_Advertising_Data_Len) < 251)) {
                        gap_context.hci_cmd_send_node.Data1 = modes_enter_param->Additional_Advertising_Data;
                        gap_context.hci_cmd_send_node.Data1_Len = modes_enter_param->Additional_Advertising_Data_Len;
                    }
                    else {
                        DBG_EPRINTF("gap_ad_len=0x%x ad_data_len=0x%x\n", cmd_param->gap_ad_len, modes_enter_param->Additional_Advertising_Data_Len);
                    }
                    cmd_param->Advertising_Data_Length = gap_ad_len + modes_enter_param->Additional_Advertising_Data_Len;
                    gap_context.hci_cmd_send_node.header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Data_t) + cmd_param->Advertising_Data_Length;
                    hci_cmd_send_req(&gap_context.hci_cmd_send_node);
                }
                else if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE) {
                    HCI_LE_Set_Extended_Advertising_Enable_t *cmd_param = NULL;
                    gap_context.hci_cmd_send_node.original_param = NULL;
                    gap_context.hci_cmd_send_node.cb = gap_hci_cmd_sent_cb;
                    gap_context.hci_cmd_send_node.header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
                    gap_context.hci_cmd_send_node.header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t) + sizeof(HCI_LE_Set_Extended_Advertising_Enable_Set_t);
                    cmd_param = &gap_context.req_context.HCI_LE_Set_Extended_Advertising_Enable;
                    cmd_param->Enable = 1;  // enable
                    cmd_param->Num_Sets = 1;
                    cmd_param->Sets[0].Advertising_Handle = peripheral_context->Advertising_Handle;
                    cmd_param->Sets[0].Duration = 0;
                    cmd_param->Sets[0].Max_Extended_Advertising_Events = 0;
                    gap_context.hci_cmd_send_node.Data0 = (uint8_t *)cmd_param;
                    gap_context.hci_cmd_send_node.Data0_Len = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t) + sizeof(HCI_LE_Set_Extended_Advertising_Enable_Set_t);
                    gap_context.hci_cmd_send_node.Data1 = NULL;
                    gap_context.hci_cmd_send_node.Data1_Len = 0;
                    hci_cmd_send_req(&gap_context.hci_cmd_send_node);
                }
                else if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
                    peripheral_context->state = GAP_PERIPHERAL_STATE_MODES_ENTERED;
                    gap_context.req_result.id = GAP_REQ_PERIPHERAL_MODES_ENTER;
                    gap_context.req_result.status = GAP_REQ_STATUS_SUCCEEDED;
                    gap_context.req_result.param.peripheral_modes_enter.peripheral_handle = (gap_handle_t)peripheral_context;
                    gap_req_completed(&gap_context.req_result);
                }
            }
            else {
                DBG_WPRINTF("Command_Opcode=0x%x Failed!!!\n", HCI_Command_Complete->Command_Opcode);
                gap_context.req_result.id = GAP_REQ_PERIPHERAL_MODES_ENTER;
                gap_context.req_result.status = GAP_REQ_STATUS_HCI_COMMAND_FAILED;
                gap_context.req_result.param.peripheral_modes_enter.peripheral_handle = (gap_handle_t)peripheral_context;
                gap_req_completed(&gap_context.req_result);
            }
        }
    }
    else if(gap_context.req_in_process->id == GAP_REQ_PERIPHERAL_MODES_EXIT) {
        gap_req_peripheral_modes_exit_param_t *modes_exit_param = &gap_context.req_in_process->param.peripheral_modes_exit;
        gap_peripheral_context_t *peripheral_context = gap_peripheral_context_get(modes_exit_param->peripheral_handle);
        if(packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
            HCI_Command_Complete_t *HCI_Command_Complete = &packet->Event_Parameter.HCI_Command_Complete;
            if(!HCI_Command_Complete->Return_Parameters.HCI_LE_Return.Status) {
                if(HCI_Command_Complete->Command_Opcode == HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE) {
                    peripheral_context->state = GAP_PERIPHERAL_STATE_IDLE;
                    gap_context.req_result.id = GAP_REQ_PERIPHERAL_MODES_EXIT;
                    gap_context.req_result.status = GAP_REQ_STATUS_SUCCEEDED;
                    gap_context.req_result.param.peripheral_modes_enter.peripheral_handle = (gap_handle_t)peripheral_context;
                    gap_req_completed(&gap_context.req_result);
                }
            }
            else {
                DBG_WPRINTF("Command_Opcode=0x%x Failed!!!\n", HCI_Command_Complete->Command_Opcode);
                gap_context.req_result.id = GAP_REQ_PERIPHERAL_MODES_EXIT;
                gap_context.req_result.status = GAP_REQ_STATUS_HCI_COMMAND_FAILED;
                gap_context.req_result.param.peripheral_modes_enter.peripheral_handle = (gap_handle_t)peripheral_context;
                gap_req_completed(&gap_context.req_result);
            }
        }
    }
}

void gap_try_to_process_next_req(void)
{
    gap_req_node_t *node = NULL;
    uint8_t req_valid = false;

    if(!gap_context.req_in_process && (gap_context.state == GAP_STATE_OPENED)) {
        node = (gap_req_node_t *)gap_context.req_list;
        while(node && !req_valid) {
            gap_context.req_in_process = node;
            if(node->id == GAP_REQ_PERIPHERAL_MODES_ENTER) {
                gap_peripheral_context_t *peripheral_context = gap_peripheral_context_get(node->param.peripheral_modes_enter.peripheral_handle);
                if(peripheral_context->state == GAP_PERIPHERAL_STATE_IDLE) {
                    HCI_LE_Set_Extended_Advertising_Parameters_v1_t *cmd_param = NULL;
                    req_valid = true;  // 请求有效退出while
                    peripheral_context->state = GAP_PERIPHERAL_STATE_MODES_ENTERING;
                    peripheral_context->address_generation_mode = node->param.peripheral_modes_enter.generation_mode;
                    memcpy(peripheral_context->Device_Name, node->param.peripheral_modes_enter.Device_Name, sizeof(peripheral_context->Device_Name));  
                    memcpy(&peripheral_context->modes, &node->param.peripheral_modes_enter.peripheral_modes, sizeof(peripheral_context->modes));
                    gap_context.hci_cmd_send_node.original_param = NULL;
                    gap_context.hci_cmd_send_node.cb = gap_hci_cmd_sent_cb;
                    gap_context.hci_cmd_send_node.header.OpCode  = HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE;
                    gap_context.hci_cmd_send_node.header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Parameters_v2_t);
                    cmd_param = &gap_context.req_context.HCI_LE_Set_Extended_Advertising_Parameters_v1;
                    cmd_param->Advertising_Handle = peripheral_context->Advertising_Handle;
                    // only Extended Advertising
                    if(node->param.peripheral_modes_enter.peripheral_modes.connection_mode == GAP_NON_CONNECTABLE_MODE) {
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
                    if(node->param.peripheral_modes_enter.generation_mode == GAP_ADDRESS_GENERATION_MODE_PUBLIC) {
                        cmd_param->Own_Address_Type = 0x00;
                    }
                    else if(node->param.peripheral_modes_enter.generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
                        cmd_param->Own_Address_Type = 0x01;
                        DBG_WPRINTF("Own_Address_Type=0x%x is not implemented!!!\n", cmd_param->Own_Address_Type);
                    }
                    else if(node->param.peripheral_modes_enter.generation_mode == GAP_ADDRESS_GENERATION_MODE_RESOLVABLE_PRIVATE) {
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
                    gap_context.hci_cmd_send_node.Data0 = (uint8_t *)cmd_param;
                    gap_context.hci_cmd_send_node.Data0_Len = sizeof(HCI_LE_Set_Extended_Advertising_Parameters_v1_t);
                    gap_context.hci_cmd_send_node.Data1 = NULL;
                    gap_context.hci_cmd_send_node.Data1_Len = 0;
                    hci_cmd_send_req(&gap_context.hci_cmd_send_node);
                }
                else {
                    gap_context.req_result.id = GAP_REQ_PERIPHERAL_MODES_ENTER;
                    gap_context.req_result.status = GAP_REQ_STATUS_REQ_INVALID;
                    gap_context.req_result.param.peripheral_modes_enter.peripheral_handle = (gap_handle_t)peripheral_context;
                    remove_node_form_list(&gap_context.req_list, (node_t *)node);
                    gap_context.req_in_process = NULL;
                    if(node->cb) {
                        node->cb(node->original_param, &gap_context.req_result);
                    }
                }
            }
            else if(node->id == GAP_REQ_PERIPHERAL_MODES_EXIT) {
                gap_peripheral_context_t *peripheral_context = gap_peripheral_context_get(node->param.peripheral_modes_enter.peripheral_handle);
                if(peripheral_context->state == GAP_PERIPHERAL_STATE_MODES_ENTERED) {
                    HCI_LE_Set_Extended_Advertising_Enable_t *cmd_param = NULL;
                    req_valid = true;  // 请求有效退出while
                    peripheral_context->state = GAP_PERIPHERAL_STATE_MODES_EXITING;
                    gap_context.hci_cmd_send_node.original_param = NULL;
                    gap_context.hci_cmd_send_node.cb = gap_hci_cmd_sent_cb;
                    gap_context.hci_cmd_send_node.header.OpCode = HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE;
                    gap_context.hci_cmd_send_node.header.Parameter_Total_Length = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t) + sizeof(HCI_LE_Set_Extended_Advertising_Enable_Set_t);
                    cmd_param = &gap_context.req_context.HCI_LE_Set_Extended_Advertising_Enable;
                    cmd_param->Enable = 0;  // enable
                    cmd_param->Num_Sets = 1;
                    cmd_param->Sets[0].Advertising_Handle = peripheral_context->Advertising_Handle;
                    cmd_param->Sets[0].Duration = 0;
                    cmd_param->Sets[0].Max_Extended_Advertising_Events = 0;
                    gap_context.hci_cmd_send_node.Data0 = (uint8_t *)cmd_param;
                    gap_context.hci_cmd_send_node.Data0_Len = sizeof(HCI_LE_Set_Extended_Advertising_Enable_t) + sizeof(HCI_LE_Set_Extended_Advertising_Enable_Set_t);
                    gap_context.hci_cmd_send_node.Data1 = NULL;
                    gap_context.hci_cmd_send_node.Data1_Len = 0;
                    hci_cmd_send_req(&gap_context.hci_cmd_send_node);
                }
                else {
                    gap_context.req_result.id = GAP_REQ_PERIPHERAL_MODES_EXIT;
                    gap_context.req_result.status = GAP_REQ_STATUS_REQ_INVALID;
                    gap_context.req_result.param.peripheral_modes_exit.peripheral_handle = (gap_handle_t)peripheral_context;
                    remove_node_form_list(&gap_context.req_list, (node_t *)node);
                    gap_context.req_in_process = NULL;
                    if(node->cb) {
                        node->cb(node->original_param, &gap_context.req_result);
                    }
                }
            }
            node = (gap_req_node_t *)node->next;
        }
    }
}

// =====================================================
// 通用的函数
// =====================================================
void gap_call_evt_handler(gap_evt_id_t evt_id, void *param)
{
    node_t *node_tmp = gap_context.evt_handler_list;
    gap_evt_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (gap_evt_handler_node_t *)node_tmp;
        DBG_IPRINTF("gap_call_evt_handler\n");
        handler_node->handle(evt_id, param, handler_node->original_param);
        node_tmp = node_tmp->next;
    }
}

uint8_t gap_advertising_handle_assignment(void)
{
    uint8_t advertising_handle = gap_context.next_advertising_handle; 

    gap_context.next_advertising_handle++; 
    return advertising_handle;
}