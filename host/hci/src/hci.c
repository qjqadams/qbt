#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_common.h"
#include "hci_transport_ui.h"
#include "port_ui.h"

#define MAX_NUM_CONNECTION  (2)
#define HCI_RECEIVE_BUFFER_NUM  (4) 
#define HCI_RECEIVE_BUFFER_SIZE  (3+255) // 取EVENT、ACL、SCO、ISO中的最大值
#define HCI_SEND_BUFFER_SIZE  (3+255)  // 取CMD、ACL、SCO、ISO中的最大值

typedef enum hci_init_state_e {
    HCI_INITIALIZING,
    HCI_INIT_COMPLETE,
} hci_init_state_t;

typedef struct hci_peer_info_s {
    uint8_t is_valid;
    uint16_t Connection_Handle;
    uint8_t Num_Data_Packets_Can_Send;  // acl or iso flow controller
} hci_peer_info_t;

typedef struct hci_receive_buffer_info_s {
    uint16_t retain_count;  // 引用计数
    uint8_t reveive_buffer[HCI_TRANSPORT_HEADER_LEN+HCI_RECEIVE_BUFFER_SIZE+HCI_TRANSPORT_TAIL_LEN];
} hci_receive_buffer_info_t;

typedef struct hci_context_s {
    uint8_t init_state;  // hci_init_state_t
    uint8_t BD_ADDR[6];
    uint8_t hci_send_busy;  // busy: Data is being sent
    uint8_t hci_can_send_cb_busy;  // busy: hci_notification_cb_t is being called
    uint8_t Num_HCI_Command_Packets;  // cmd flow control
    uint16_t ACL_Data_Packet_Length;
    uint8_t Total_Num_LE_ACL_Data_Packets;  // acl flow controller
    uint16_t ISO_Data_Packet_Length;
    uint8_t Total_Num_ISO_Data_Packets;  // iso flow controller
    hci_receive_buffer_info_t receive_buffer_info[HCI_RECEIVE_BUFFER_NUM];
    uint8_t send_buffer[HCI_TRANSPORT_HEADER_LEN+HCI_SEND_BUFFER_SIZE+HCI_TRANSPORT_TAIL_LEN];
    hci_peer_info_t peer_info[MAX_NUM_CONNECTION];
    node_t *can_send_notification_list;
    node_t *handler_list;
    hci_transport_t *transport;
} hci_context_t;
hci_context_t hci_context = {0};

static void hci_try_to_call_next_can_sand_notification(void);

static inline hci_peer_info_t *hci_peer_info_get_by_handle(uint16_t conn_hdl)
{
    uint8_t i = 0;

    for(; i < MAX_NUM_CONNECTION; i++) {
        if(hci_context.peer_info[i].is_valid 
            && hci_context.peer_info[i].Connection_Handle == conn_hdl) {
            return &hci_context.peer_info[i];
        }
    }
    DBG_WPRINTF("hci_peer_info_get_by_handle(0x%x) failed!!!\n", conn_hdl);
    return NULL;
}

static inline void hci_peer_info_remove_by_handle(uint16_t conn_hdl)
{
    uint8_t i = 0;

    for(; i < MAX_NUM_CONNECTION; i++) {
        if(hci_context.peer_info[i].is_valid 
            && hci_context.peer_info[i].Connection_Handle == conn_hdl) {
            hci_context.peer_info[i].is_valid = false;
        }
    }
}

static inline hci_peer_info_t *hci_empty_peer_info_get(void)
{
    uint8_t i = 0;

    for(; i < MAX_NUM_CONNECTION; i++) {
        if(!hci_context.peer_info[i].is_valid) {
            hci_context.peer_info[i].is_valid = true;
            return &hci_context.peer_info[i];
        }
    }
    DBG_WPRINTF("hci_empty_peer_info_get failed!!!\n");
    return NULL;
}

static uint8_t *hci_reveive_buffer_alloc(void)
{
    uint8_t i = 0;

    for(; i < HCI_RECEIVE_BUFFER_NUM; i++) {
        if(!hci_context.receive_buffer_info[i].retain_count) {
            hci_context.receive_buffer_info[i].retain_count++;
            return hci_context.receive_buffer_info[i].reveive_buffer;
        }
    }
    DBG_EPRINTF("hci_reveive_buffer_alloc failed!!!\n");
    return NULL;
}

// static void hci_reveive_buffer_release(uint8_t *buffer)
// {
//     uint8_t i = 0;

//     for(; i < HCI_RECEIVE_BUFFER_NUM; i++) {
//         if(hci_context.receive_buffer_info[i].retain_count
//             && (hci_context.receive_buffer_info[i].reveive_buffer == buffer)) {
//             hci_context.receive_buffer_info[i].retain_count--;
//             return;
//         }
//     }
//     DBG_WPRINTF("unknow buffer=0x%x\n", buffer);
// }

void hci_packet_retain(uint8_t *packet)
{
    uint8_t i = 0;

    for(; i < HCI_RECEIVE_BUFFER_NUM; i++) {
        if(hci_context.receive_buffer_info[i].retain_count 
            && ((hci_context.receive_buffer_info[i].reveive_buffer+HCI_TRANSPORT_HEADER_LEN) == packet)) {
            hci_context.receive_buffer_info[i].retain_count++;
        }
    }
}

void hci_packet_release(uint8_t *packet)
{
    uint8_t i = 0;

    for(; i < HCI_RECEIVE_BUFFER_NUM; i++) {
        if(hci_context.receive_buffer_info[i].retain_count 
            && ((hci_context.receive_buffer_info[i].reveive_buffer+HCI_TRANSPORT_HEADER_LEN) == packet)) {
            hci_context.receive_buffer_info[i].retain_count--;
            return;
        }
    }
    DBG_WPRINTF("unknow packet=0x%x\n", packet);
}

static void hci_call_events_handler(uint8_t event_id, void *param)
{
    node_t *node_tmp = hci_context.handler_list;
    hci_events_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (hci_events_handler_node_t *)node_tmp;
        DBG_IPRINTF("hci_call_events_handler\n");
        handler_node->handle(event_id, param, handler_node->original_param);
        node_tmp = node_tmp->next;
    }
}

static void hci_can_send_async_cb(void *param)
{
    hci_can_send_notification_node_t *notification_node = param;

    notification_node->cb(notification_node->param);
    hci_context.hci_can_send_cb_busy = false;
    // No packet may be sent in the callback so try to send the next packet
    hci_try_to_call_next_can_sand_notification();
}

static void hci_try_to_call_next_can_sand_notification(void)
{
    hci_can_send_notification_node_t *notification_node = NULL;
    hci_peer_info_t *info = NULL;

	if(!hci_context.hci_send_busy && !hci_context.hci_can_send_cb_busy) {
        notification_node = (hci_can_send_notification_node_t *)hci_context.can_send_notification_list;
        while(notification_node) {
            if(notification_node->type == HCI_SEND_DATA_CMD) {
                if(hci_context.Num_HCI_Command_Packets) {
                    break;
                }
            }
            else if(notification_node->type == HCI_SEND_DATA_ACL) {
                info = hci_peer_info_get_by_handle(notification_node->Connection_Handle);
                if(info && info->Num_Data_Packets_Can_Send) {
                    break;
                }
            }
            else {
                DBG_EPRINTF("type == 0x%x is not implemented\n", notification_node->type);
            }
        }
    }
    DBG_IPRINTF("hci_send_busy=0x%x hci_can_send_cb_busy=0x%x notification_node=0x%x\n", hci_context.hci_send_busy, hci_context.hci_can_send_cb_busy, notification_node);

    if(notification_node) {
        remove_node_form_list(&hci_context.can_send_notification_list, (node_t *)notification_node);
        hci_context.hci_can_send_cb_busy = true;
        // Asynchronous call required
        port_async_call_func(hci_can_send_async_cb, notification_node);
    }
}

static void hci_event_packet_handle(hci_event_packet_t *event_packet)
{
    // for(uint16_t tmp=0; tmp < event_packet->header.Parameter_Total_Length; tmp++) {
	// 	DBG_IPRINTF("%x-", *((uint8_t *)&event_packet->Event_Parameter + tmp));
	// }
    DBG_IPRINTF("hci_event_packet_handle: init_state=%x event_code=%x event_packet=%x\n", hci_context.init_state, event_packet->header.Event_Code, event_packet);
    if(hci_context.init_state != HCI_INIT_COMPLETE) {
        if(event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
            hci_cmd_packet_t *cmd_packet = (hci_cmd_packet_t *)&hci_context.send_buffer[HCI_TRANSPORT_HEADER_LEN];
            
            DBG_IPRINTF("HCI_COMMAND_COMPLETE_EVENT Received: Num_HCI_Command_Packets=%x Command_Opcode=%x\n", event_packet->Event_Parameter.HCI_Command_Complete.Num_HCI_Command_Packets
                , event_packet->Event_Parameter.HCI_Command_Complete.Command_Opcode);
            hci_context.Num_HCI_Command_Packets = event_packet->Event_Parameter.HCI_Command_Complete.Num_HCI_Command_Packets;
            switch (event_packet->Event_Parameter.HCI_Command_Complete.Command_Opcode) {
            case HCI_RESET_OPCODE:
                DBG_IPRINTF("HCI_RESET_OPCODE: status=%x\n", event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_Reset_Return.Status);
                cmd_packet->header.OpCode = HCI_LE_READ_SUPPORTED_STATES_OPCODE;
                cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Read_Supported_States_t);
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
                break;
            case HCI_LE_READ_SUPPORTED_STATES_OPCODE:{
                uint8_t *LE_States = event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_LE_Read_Supported_States_Return.LE_States;

                DBG_IPRINTF("HCI_LE_READ_SUPPORTED_STATES_OPCODE LE_States=%x %x %x %x %x %x %x %x\n"
                    , LE_States[0], LE_States[1], LE_States[2], LE_States[3], LE_States[4], LE_States[5], LE_States[6], LE_States[7]);
                cmd_packet->header.OpCode = HCI_READ_BD_ADDR_OPCODE;
                cmd_packet->header.Parameter_Total_Length = sizeof(HCI_Read_BD_ADDR_t);
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
                break;
            }
            case HCI_READ_BD_ADDR_OPCODE:{
                uint8_t *BD_ADDR = event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_Read_BD_ADDR_Return.BD_ADDR;

                DBG_IPRINTF("HCI_READ_BD_ADDR_OPCODE: BD_ADDR=%x %x %x %x %x %x\n", BD_ADDR[0], BD_ADDR[1], BD_ADDR[2], BD_ADDR[3], BD_ADDR[4], BD_ADDR[5]);
                memcpy(hci_context.BD_ADDR, BD_ADDR, sizeof(hci_context.BD_ADDR));
                cmd_packet->header.OpCode = HCI_LE_READ_BUFFER_SIZE_V2_OPCODE;
                cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Read_Buffer_Size_v2_t);
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
                break;
            }
            case HCI_LE_READ_BUFFER_SIZE_V2_OPCODE:{
                HCI_LE_Read_Buffer_Size_v2_Return_t *HCI_LE_Read_Buffer_Size_v2_Return = &event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_LE_Read_Buffer_Size_v2_Return;

                hci_context.ACL_Data_Packet_Length = (HCI_SEND_BUFFER_SIZE > HCI_LE_Read_Buffer_Size_v2_Return->LE_ACL_Data_Packet_Length) 
                    ? HCI_LE_Read_Buffer_Size_v2_Return->LE_ACL_Data_Packet_Length : HCI_SEND_BUFFER_SIZE;
                hci_context.Total_Num_LE_ACL_Data_Packets = HCI_LE_Read_Buffer_Size_v2_Return->Total_Num_LE_ACL_Data_Packets;
                hci_context.ISO_Data_Packet_Length = (HCI_SEND_BUFFER_SIZE > HCI_LE_Read_Buffer_Size_v2_Return->ISO_Data_Packet_Length) 
                    ? HCI_LE_Read_Buffer_Size_v2_Return->ISO_Data_Packet_Length : HCI_SEND_BUFFER_SIZE;
                hci_context.Total_Num_ISO_Data_Packets = HCI_LE_Read_Buffer_Size_v2_Return->Total_Num_ISO_Data_Packets;
                DBG_IPRINTF("HCI_LE_READ_BUFFER_SIZE_V2_OPCODE: LE_ACL_Data_Packet_Length=%x Total_Num_LE_ACL_Data_Packets=%x ISO_Data_Packet_Length=%x Total_Num_ISO_Data_Packets=%x\n"
                    , hci_context.ACL_Data_Packet_Length, hci_context.Total_Num_LE_ACL_Data_Packets, hci_context.ISO_Data_Packet_Length, hci_context.Total_Num_ISO_Data_Packets);
                cmd_packet->header.OpCode = HCI_HOST_BUFFER_SIZE_OPCODE;
                cmd_packet->Parameter.HCI_Host_Buffer_Size.Host_ACL_Data_Packet_Length = HCI_RECEIVE_BUFFER_SIZE;
                cmd_packet->Parameter.HCI_Host_Buffer_Size.Host_Synchronous_Data_Packet_Length = HCI_RECEIVE_BUFFER_SIZE > 0xFF ? 0xFF : HCI_RECEIVE_BUFFER_SIZE;
                cmd_packet->Parameter.HCI_Host_Buffer_Size.Host_Total_Num_ACL_Data_Packets = 1;
                cmd_packet->Parameter.HCI_Host_Buffer_Size.Host_Total_Num_Synchronous_Data_Packets = 1;
                cmd_packet->header.Parameter_Total_Length = sizeof(HCI_Host_Buffer_Size_t);
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
                break;
            }
            case HCI_HOST_BUFFER_SIZE_OPCODE:{
                uint8_t Status = event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_Host_Buffer_Size_Return.Status;

                DBG_IPRINTF("HCI_HOST_BUFFER_SIZE_OPCODE Status=0x%x\n", Status);
                cmd_packet->header.OpCode = HCI_LE_READ_LOCAL_SUPPORTED_FEATURES_OPCODE;
                cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Read_Local_Supported_Features_t);
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
                break;
            }
            case HCI_LE_READ_LOCAL_SUPPORTED_FEATURES_OPCODE:{
                uint8_t *LE_Features = event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_LE_Read_Local_Supported_Features_Return.LE_Features;

                DBG_IPRINTF("HCI_LE_READ_LOCAL_SUPPORTED_FEATURES_OPCODE LE_Features=%x %x %x %x %x %x %x %x\n"
                    , LE_Features[0], LE_Features[1], LE_Features[2], LE_Features[3], LE_Features[4], LE_Features[5], LE_Features[6], LE_Features[7]);
                cmd_packet->header.OpCode = HCI_SET_EVENT_MASK_OPCODE;
                cmd_packet->header.Parameter_Total_Length = sizeof(HCI_Set_Event_Mask_t);
                cmd_packet->Parameter.HCI_Set_Event_Mask.Event_Mask[0] = 0xFF;
                cmd_packet->Parameter.HCI_Set_Event_Mask.Event_Mask[1] = 0xFF;
                cmd_packet->Parameter.HCI_Set_Event_Mask.Event_Mask[2] = 0xFF;
                cmd_packet->Parameter.HCI_Set_Event_Mask.Event_Mask[3] = 0xFF;
                cmd_packet->Parameter.HCI_Set_Event_Mask.Event_Mask[4] = 0xFF;
                cmd_packet->Parameter.HCI_Set_Event_Mask.Event_Mask[5] = 0xFF;
                cmd_packet->Parameter.HCI_Set_Event_Mask.Event_Mask[6] = 0xFF;
                cmd_packet->Parameter.HCI_Set_Event_Mask.Event_Mask[7] = 0x3F;
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
                break;
            }
            case HCI_SET_EVENT_MASK_OPCODE: {
                uint8_t Status = event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_Set_Event_Mask_Return.Status;

                DBG_IPRINTF("HCI_SET_EVENT_MASK_OPCODE Status=0x%x\n", Status);
                cmd_packet->header.OpCode = HCI_LE_SET_EVENT_MASK_OPCODE;
                cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Set_Event_Mask_t);
                cmd_packet->Parameter.HCI_LE_Set_Event_Mask.LE_Event_Mask[0] = 0xFF;
                cmd_packet->Parameter.HCI_LE_Set_Event_Mask.LE_Event_Mask[1] = 0xFF;
                cmd_packet->Parameter.HCI_LE_Set_Event_Mask.LE_Event_Mask[2] = 0xFF;
                cmd_packet->Parameter.HCI_LE_Set_Event_Mask.LE_Event_Mask[3] = 0x7F;
                cmd_packet->Parameter.HCI_LE_Set_Event_Mask.LE_Event_Mask[4] = 0x06;
                cmd_packet->Parameter.HCI_LE_Set_Event_Mask.LE_Event_Mask[5] = 0x00;
                cmd_packet->Parameter.HCI_LE_Set_Event_Mask.LE_Event_Mask[6] = 0x00;
                cmd_packet->Parameter.HCI_LE_Set_Event_Mask.LE_Event_Mask[7] = 0x00;
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
                break;
            }
            case HCI_LE_SET_EVENT_MASK_OPCODE: {
                uint8_t Status = event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_LE_Set_Event_Mask_Return.Status;

                DBG_IPRINTF("HCI_LE_SET_EVENT_MASK_OPCODE Status=0x%x\n", Status);
                cmd_packet->header.OpCode = HCI_LE_SET_HOST_FEATURE_OPCODE;
                cmd_packet->Parameter.HCI_LE_Set_Host_Feature.Bit_Number = 0x26;
                cmd_packet->Parameter.HCI_LE_Set_Host_Feature.Bit_Value = 0x01;
                hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
                break;
            }
            case HCI_LE_SET_HOST_FEATURE_OPCODE: {
                uint8_t Status = event_packet->Event_Parameter.HCI_Command_Complete.Return_Parameters.HCI_LE_Set_Host_Feature_Return.Status;

                DBG_IPRINTF("HCI_LE_SET_HOST_FEATURE_OPCODE Status=0x%x\n", Status);
                // init complete
                hci_context.init_state = HCI_INIT_COMPLETE;
                hci_context.hci_send_busy = false;
                hci_context.hci_can_send_cb_busy = false;
                hci_call_events_handler(HCI_EVT_OPENED, NULL);
                break;
            }
            default:
                break;
            }
        }
    }
    else {
        if(event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
            DBG_IPRINTF("HCI_COMMAND_COMPLETE_EVENT Received: Num_HCI_Command_Packets=%x Command_Opcode=%x\n", event_packet->Event_Parameter.HCI_Command_Complete.Num_HCI_Command_Packets
                , event_packet->Event_Parameter.HCI_Command_Complete.Command_Opcode);
            hci_context.Num_HCI_Command_Packets = event_packet->Event_Parameter.HCI_Command_Complete.Num_HCI_Command_Packets;
            hci_try_to_call_next_can_sand_notification();
        }
        else if(event_packet->header.Event_Code == HCI_COMMAND_STATUS_EVENT_CODE) {
            DBG_IPRINTF("HCI_COMMAND_STATUS_EVENT Received: Status=%x Num_HCI_Command_Packets=%x Command_Opcode=%x\n", event_packet->Event_Parameter.HCI_Command_Status.Status
                , event_packet->Event_Parameter.HCI_Command_Status.Num_HCI_Command_Packets, event_packet->Event_Parameter.HCI_Command_Complete.Command_Opcode);
            hci_context.Num_HCI_Command_Packets = event_packet->Event_Parameter.HCI_Command_Status.Num_HCI_Command_Packets;
            hci_try_to_call_next_can_sand_notification();
        }
        else if(event_packet->header.Event_Code == HCI_HARDWARE_ERROR_EVENT_CODE) {
            DBG_IPRINTF("HCI_HARDWARE_ERROR_EVENT Received: Hardware_Code=%x\n", event_packet->Event_Parameter.HCI_Hardware_Error.Hardware_Code);
        }
        else if(event_packet->header.Event_Code == HCI_NUMBER_OF_COMPLETED_PACKET_CODE) {
            HCI_Number_Of_Completed_Packet_t *HCI_Number_Of_Completed_Packet = &event_packet->Event_Parameter.HCI_Number_Of_Completed_Packet;
            HCI_Number_Of_Completed_Packet_Tuple_t *Tuple = HCI_Number_Of_Completed_Packet->Tuple;
            hci_peer_info_t *info = NULL;
            uint8_t i = 0;

            for(; i < HCI_Number_Of_Completed_Packet->Num_Handles; i++) {
                info = hci_peer_info_get_by_handle(Tuple->Connection_Handle);
                info->Num_Data_Packets_Can_Send += Tuple[i].Num_Completed_Packets;
            }
            hci_try_to_call_next_can_sand_notification();
        }
        else if(event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
            HCI_Disconnection_Complete_t *HCI_Disconnection_Complete = &event_packet->Event_Parameter.HCI_Disconnection_Complete;
            
            DBG_IPRINTF("HCI_DISCONNECTION_COMPLETE_EVENT Received: Status=%x Connection_Handle=%x Reason=%x\n"
                , HCI_Disconnection_Complete->Status, HCI_Disconnection_Complete->Connection_Handle, HCI_Disconnection_Complete->Reason);
            if(!HCI_Disconnection_Complete->Status) {
                hci_peer_info_remove_by_handle(HCI_Disconnection_Complete->Connection_Handle);
            }
        }
        else if(event_packet->header.Event_Code == HCI_META_EVENT_CODE) {
            if(event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_CONNECTION_COMPLETE_SUBEVENT_CODE) {
                HCI_LE_Connection_Complete_t *HCI_LE_Connection_Complete = &event_packet->Event_Parameter.HCI_LE_Connection_Complete;
                hci_peer_info_t *info = NULL;

                DBG_IPRINTF("HCI_LE_CONNECTION_COMPLETE_EVENT Received: Status=%x Connection_Handle=%x Role=%d Peer_Address_Type=%x Peer_Address=%x:%x:%x:%x:%x:%x\n"
                    , HCI_LE_Connection_Complete->Status, HCI_LE_Connection_Complete->Connection_Handle, HCI_LE_Connection_Complete->Role, HCI_LE_Connection_Complete->Peer_Address_Type
                    , HCI_LE_Connection_Complete->Peer_Address[5], HCI_LE_Connection_Complete->Peer_Address[4], HCI_LE_Connection_Complete->Peer_Address[3]
                    , HCI_LE_Connection_Complete->Peer_Address[2], HCI_LE_Connection_Complete->Peer_Address[1], HCI_LE_Connection_Complete->Peer_Address[0]);
                if(!HCI_LE_Connection_Complete->Status) {
                    info = hci_empty_peer_info_get();
                    if(info) {
                        info->Connection_Handle = HCI_LE_Connection_Complete->Connection_Handle;
                        info->Num_Data_Packets_Can_Send = hci_context.Total_Num_LE_ACL_Data_Packets;  // acl
                    }
                }
            }
            else if(event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE) {
                HCI_LE_Enhanced_Connection_Complete_v1_t *HCI_LE_Enhanced_Connection_Complete_v1 = &event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1;
                hci_peer_info_t *info = NULL;

                DBG_IPRINTF("HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_EVENT Received: Status=%x Connection_Handle=%x Role=%d Peer_Address_Type=%x Peer_Address=%x:%x:%x:%x:%x:%x\n"
                    , HCI_LE_Enhanced_Connection_Complete_v1->Status, HCI_LE_Enhanced_Connection_Complete_v1->Connection_Handle, HCI_LE_Enhanced_Connection_Complete_v1->Role
                    , HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address_Type, HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[5], HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[4]
                    , HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[3], HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[2], HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[1]
                    , HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[0]);
                if(!HCI_LE_Enhanced_Connection_Complete_v1->Status) {
                    info = hci_empty_peer_info_get();
                    if(info) {
                        info->Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v1->Connection_Handle;
                        info->Num_Data_Packets_Can_Send = hci_context.Total_Num_LE_ACL_Data_Packets;  // acl
                    }
                }
            }
            else if(event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_SUBEVENT_CODE) {
                HCI_LE_Enhanced_Connection_Complete_v2_t *HCI_LE_Enhanced_Connection_Complete_v2 = &event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v2;
                hci_peer_info_t *info = NULL;

                DBG_IPRINTF("HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_EVENT Received: Status=%x Connection_Handle=%x Role=%d Peer_Address_Type=%x Peer_Address=%x:%x:%x:%x:%x:%x Advertising_Handle=%x Sync_Handle=%x\n"
                    , HCI_LE_Enhanced_Connection_Complete_v2->Status, HCI_LE_Enhanced_Connection_Complete_v2->Connection_Handle, HCI_LE_Enhanced_Connection_Complete_v2->Role
                    , HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address_Type, HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[5], HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[4]
                    , HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[3], HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[2], HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[1]
                    , HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[0], HCI_LE_Enhanced_Connection_Complete_v2->Advertising_Handle, HCI_LE_Enhanced_Connection_Complete_v2->Sync_Handle);
                if(!HCI_LE_Enhanced_Connection_Complete_v2->Status) {
                    info = hci_empty_peer_info_get();
                    if(info) {
                        info->Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v2->Connection_Handle;
                        info->Num_Data_Packets_Can_Send = hci_context.Total_Num_LE_ACL_Data_Packets;  // acl
                    }
                }
            }
        }

        hci_call_events_handler(HCI_EVT_EVENT_PACKET_RECEIVED, event_packet);
    }
    hci_packet_release((uint8_t *)event_packet);
}

static void hci_acl_packet_handle(hci_acl_packet_t *acl_packet)
{
    hci_call_events_handler(HCI_EVT_ACL_PACKET_RECEIVED, acl_packet);
    hci_packet_release((uint8_t *)acl_packet);
}

static void hci_packet_sent_cb(void *param)
{
    hci_context.hci_send_busy = false;
    hci_try_to_call_next_can_sand_notification();
}

hci_cmd_packet_t *hci_cmd_send_buffer_get(void)
{
    return (hci_cmd_packet_t *)&hci_context.send_buffer[HCI_TRANSPORT_HEADER_LEN];
}

hci_acl_packet_t *hci_acl_send_buffer_get(void)
{
    return (hci_acl_packet_t *)&hci_context.send_buffer[HCI_TRANSPORT_HEADER_LEN];
}

uint16_t hci_acl_max_len_get(void)
{
    return hci_context.ACL_Data_Packet_Length;
}

void hci_cmd_packet_send(hci_cmd_packet_t *cmd_packet)
{
    if(!hci_context.hci_send_busy && ((uint8_t *)cmd_packet == &hci_context.send_buffer[HCI_TRANSPORT_HEADER_LEN])) {
        hci_context.hci_send_busy = true;
        hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, hci_packet_sent_cb, NULL);
    }
    else {
        DBG_EPRINTF("hci_send_busy=0x%x hci_can_send_cb_busy=0x%x cmd_packet=0x%x send_buffer=0x%x\n"
            , hci_context.hci_send_busy, hci_context.hci_can_send_cb_busy, cmd_packet, &hci_context.send_buffer[HCI_TRANSPORT_HEADER_LEN]);
    }
}

void hci_acl_packet_send(hci_acl_packet_t *acl_packet)
{
    if(!hci_context.hci_send_busy && ((uint8_t *)acl_packet == &hci_context.send_buffer[HCI_TRANSPORT_HEADER_LEN])) {
        hci_context.hci_send_busy = true;
        hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_ACL, hci_context.send_buffer, hci_packet_sent_cb, NULL);
    }
    else {
        DBG_EPRINTF("hci_acl_packet_send: Can't send now!!!\n");
    }
}

void hci_cmd_can_send_notification_add(hci_can_send_notification_node_t *notification_node)
{
    notification_node->type = HCI_SEND_DATA_CMD;
    if(!add_node_to_tail(&hci_context.can_send_notification_list, (node_t *)notification_node)) {
        DBG_WPRINTF("hci_cmd_can_send_notification_add: add_node_to_tail failed!!! cb=0x%x\n", notification_node->cb);
    }
    hci_try_to_call_next_can_sand_notification();
}

void hci_acl_can_send_notification_add(hci_can_send_notification_node_t *notification_node, uint8_t add_to_tail)
{
    notification_node->type = HCI_SEND_DATA_ACL;
    if(add_to_tail) {
        if(!add_node_to_tail(&hci_context.can_send_notification_list, (node_t *)notification_node)) {
            DBG_WPRINTF("hci_acl_can_send_notification_add: add_node_to_tail failed!!! cb=0x%x\n", notification_node->cb);
        }
    }
    else {
        if(!add_node_to_head(&hci_context.can_send_notification_list, (node_t *)notification_node)) {
            DBG_WPRINTF("hci_acl_can_send_notification_add: add_node_to_head failed!!! cb=0x%x\n", notification_node->cb);
        }
    }
    hci_try_to_call_next_can_sand_notification();
}

uint8_t hci_events_handler_register(hci_events_handler_node_t *handler_node)
{
    if(!add_node_to_tail(&hci_context.handler_list, (node_t *)handler_node)) {
        DBG_WPRINTF("add_node_to_tail fialed!!!\n");
        return false;
    }
    return true;
}

uint8_t hci_events_handler_unregister(hci_events_handler_node_t *handler_node)
{
    if(!remove_node_form_list(&hci_context.handler_list, (node_t *)handler_node)) {
        DBG_WPRINTF("remove_node_form_list fialed!!!\n");
        return false;
    }
    return true;
}

void hci_init(transport_type_t transport_type)
{
    if(transport_type == TRANSPORT_H4) {
        hci_cmd_packet_t *cmd_packet = (hci_cmd_packet_t *)&hci_context.send_buffer[HCI_TRANSPORT_HEADER_LEN];

        hci_context.transport = &hci_transport_h4;
        hci_context.transport->init(hci_event_packet_handle, hci_acl_packet_handle, hci_reveive_buffer_alloc);
        // reset controller
        hci_context.init_state = HCI_INITIALIZING;
        hci_context.hci_send_busy = true;
        hci_context.hci_can_send_cb_busy = true;
        cmd_packet->header.OpCode = HCI_RESET_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_Reset_t);
        hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
    }
    else {
        DBG_WPRINTF("hci_init: transport_type=%x unknow!!!\n", transport_type);
    }
}
