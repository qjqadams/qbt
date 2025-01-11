#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_internal.h"
#include "port_ui.h"

static void hci_event_packet_handler(hci_event_packet_t *event_packet)
{
    // for(uint16_t tmp=0; tmp < event_packet->header.Parameter_Total_Length; tmp++) {
	// 	DBG_IPRINTF("%x-", *((uint8_t *)&event_packet->Event_Parameter + tmp));
	// }
    DBG_IPRINTF("hci_event_packet_handler: state=%x event_code=%x event_packet=%x\n", hci_context.state, event_packet->header.Event_Code, event_packet);
    if(hci_context.state == HCI_STATE_INITIALIZING) {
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
                hci_evt_opened_param_t evt_param = {0};
                DBG_IPRINTF("HCI_LE_SET_HOST_FEATURE_OPCODE Status=0x%x\n", Status);
                // init complete
                hci_context.state = HCI_STATE_OPENED;
                hci_context.send_ready = true;
                memcpy(evt_param.public_device_address, hci_context.BD_ADDR, sizeof(hci_context.BD_ADDR));
                evt_param.acl_max_len = hci_context.ACL_Data_Packet_Length;
                evt_param.iso_max_len = hci_context.ISO_Data_Packet_Length;
                hci_call_events_handler(HCI_EVT_OPENED, &hci_context.evt_param);
                // 尝试发送第一个cmd
                hci_try_to_send_next_cmd();
                break;
            }
            default:
                break;
            }
        }
    }
    else if(hci_context.state == HCI_STATE_OPENED) {
        if(event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
            DBG_IPRINTF("HCI_COMMAND_COMPLETE_EVENT Received: Num_HCI_Command_Packets=%x Command_Opcode=%x\n", event_packet->Event_Parameter.HCI_Command_Complete.Num_HCI_Command_Packets
                , event_packet->Event_Parameter.HCI_Command_Complete.Command_Opcode);
            hci_context.Num_HCI_Command_Packets = event_packet->Event_Parameter.HCI_Command_Complete.Num_HCI_Command_Packets;
            hci_cmd_send_completed(event_packet);
        }
        else if(event_packet->header.Event_Code == HCI_COMMAND_STATUS_EVENT_CODE) {
            DBG_IPRINTF("HCI_COMMAND_STATUS_EVENT Received: Status=%x Num_HCI_Command_Packets=%x Command_Opcode=%x\n", event_packet->Event_Parameter.HCI_Command_Status.Status
                , event_packet->Event_Parameter.HCI_Command_Status.Num_HCI_Command_Packets, event_packet->Event_Parameter.HCI_Command_Complete.Command_Opcode);
            hci_context.Num_HCI_Command_Packets = event_packet->Event_Parameter.HCI_Command_Status.Num_HCI_Command_Packets;
            hci_cmd_send_completed(event_packet);
        }
        else if(event_packet->header.Event_Code == HCI_HARDWARE_ERROR_EVENT_CODE) {
            DBG_IPRINTF("HCI_HARDWARE_ERROR_EVENT Received: Hardware_Code=%x\n", event_packet->Event_Parameter.HCI_Hardware_Error.Hardware_Code);
        }
        else if(event_packet->header.Event_Code == HCI_NUMBER_OF_COMPLETED_PACKET_CODE) {
            HCI_Number_Of_Completed_Packet_t *HCI_Number_Of_Completed_Packet = &event_packet->Event_Parameter.HCI_Number_Of_Completed_Packet;
            HCI_Number_Of_Completed_Packet_Tuple_t *Tuple = HCI_Number_Of_Completed_Packet->Tuple;
            hci_connection_resource_t *resource = NULL;
            uint8_t i = 0;
            for(; i < HCI_Number_Of_Completed_Packet->Num_Handles; i++) {
                resource = hci_connection_resource_get(Tuple->Connection_Handle);
                resource->Num_Data_Packets_Can_Send += Tuple[i].Num_Completed_Packets;
            }
            // TODO: if(is iso) hci_try_to_send_next_acl();
            hci_try_to_send_next_acl();
        }
        else {
            if(event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
                HCI_Disconnection_Complete_t *HCI_Disconnection_Complete = &event_packet->Event_Parameter.HCI_Disconnection_Complete;
                DBG_IPRINTF("HCI_DISCONNECTION_COMPLETE_EVENT Received: Status=%x Connection_Handle=%x Reason=%x\n"
                    , HCI_Disconnection_Complete->Status, HCI_Disconnection_Complete->Connection_Handle, HCI_Disconnection_Complete->Reason);
                if(!HCI_Disconnection_Complete->Status) {
                    hci_connection_resource_release(HCI_Disconnection_Complete->Connection_Handle);
                    // TODO: 对应清除acl_list或iso_list中该链路的包
                }
            }
            else if(event_packet->header.Event_Code == HCI_META_EVENT_CODE) {
                if(event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_CONNECTION_COMPLETE_SUBEVENT_CODE) {
                    HCI_LE_Connection_Complete_t *HCI_LE_Connection_Complete = &event_packet->Event_Parameter.HCI_LE_Connection_Complete;
                    hci_connection_resource_t *resource = NULL;
                    DBG_IPRINTF("HCI_LE_CONNECTION_COMPLETE_EVENT Received: Status=%x Connection_Handle=%x Role=0x%x Peer_Address_Type=%x Peer_Address=%x:%x:%x:%x:%x:%x\n"
                        , HCI_LE_Connection_Complete->Status, HCI_LE_Connection_Complete->Connection_Handle, HCI_LE_Connection_Complete->Role, HCI_LE_Connection_Complete->Peer_Address_Type
                        , HCI_LE_Connection_Complete->Peer_Address[5], HCI_LE_Connection_Complete->Peer_Address[4], HCI_LE_Connection_Complete->Peer_Address[3]
                        , HCI_LE_Connection_Complete->Peer_Address[2], HCI_LE_Connection_Complete->Peer_Address[1], HCI_LE_Connection_Complete->Peer_Address[0]);
                    if(!HCI_LE_Connection_Complete->Status) {
                        resource = hci_connection_resource_alloc();
                        if(resource) {
                            resource->Connection_Handle = HCI_LE_Connection_Complete->Connection_Handle;
                            resource->Num_Data_Packets_Can_Send = hci_context.Total_Num_LE_ACL_Data_Packets;  // acl
                            // TODO: if(is iso) hci_try_to_send_next_acl();
                            hci_try_to_send_next_acl();
                        }
                    }
                }
                else if(event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE) {
                    HCI_LE_Enhanced_Connection_Complete_v1_t *HCI_LE_Enhanced_Connection_Complete_v1 = &event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1;
                    hci_connection_resource_t *resource = NULL;
                    DBG_IPRINTF("HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_EVENT Received: Status=%x Connection_Handle=%x Role=0x%x Peer_Address_Type=%x Peer_Address=%x:%x:%x:%x:%x:%x\n"
                        , HCI_LE_Enhanced_Connection_Complete_v1->Status, HCI_LE_Enhanced_Connection_Complete_v1->Connection_Handle, HCI_LE_Enhanced_Connection_Complete_v1->Role
                        , HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address_Type, HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[5], HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[4]
                        , HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[3], HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[2], HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[1]
                        , HCI_LE_Enhanced_Connection_Complete_v1->Peer_Address[0]);
                    if(!HCI_LE_Enhanced_Connection_Complete_v1->Status) {
                        resource = hci_connection_resource_alloc();
                        if(resource) {
                            resource->Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v1->Connection_Handle;
                            resource->Num_Data_Packets_Can_Send = hci_context.Total_Num_LE_ACL_Data_Packets;  // acl
                            // TODO: if(is iso) hci_try_to_send_next_acl();
                            DBG_IPRINTF("Connection_Handle=0x%x Num_Data_Packets_Can_Send=0x%x\n", resource->Connection_Handle, resource->Num_Data_Packets_Can_Send);
                            hci_try_to_send_next_acl();
                        }
                    }
                }
                else if(event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_SUBEVENT_CODE) {
                    HCI_LE_Enhanced_Connection_Complete_v2_t *HCI_LE_Enhanced_Connection_Complete_v2 = &event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v2;
                    hci_connection_resource_t *resource = NULL;
                    DBG_IPRINTF("HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_EVENT Received: Status=%x Connection_Handle=%x Role=0x%x Peer_Address_Type=%x Peer_Address=%x:%x:%x:%x:%x:%x Advertising_Handle=%x Sync_Handle=%x\n"
                        , HCI_LE_Enhanced_Connection_Complete_v2->Status, HCI_LE_Enhanced_Connection_Complete_v2->Connection_Handle, HCI_LE_Enhanced_Connection_Complete_v2->Role
                        , HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address_Type, HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[5], HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[4]
                        , HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[3], HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[2], HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[1]
                        , HCI_LE_Enhanced_Connection_Complete_v2->Peer_Address[0], HCI_LE_Enhanced_Connection_Complete_v2->Advertising_Handle, HCI_LE_Enhanced_Connection_Complete_v2->Sync_Handle);
                    if(!HCI_LE_Enhanced_Connection_Complete_v2->Status) {
                        resource = hci_connection_resource_alloc();
                        if(resource) {
                            resource->Connection_Handle = HCI_LE_Enhanced_Connection_Complete_v2->Connection_Handle;
                            resource->Num_Data_Packets_Can_Send = hci_context.Total_Num_LE_ACL_Data_Packets;  // acl
                            // TODO: if(is iso) hci_try_to_send_next_acl();
                            hci_try_to_send_next_acl();
                        }
                    }
                }
            }
            hci_call_events_handler(HCI_EVT_EVENT_PACKET_RECEIVED, event_packet);
        }
    }
}

static void hci_acl_packet_handler(hci_acl_packet_t *acl_packet)
{
    hci_call_events_handler(HCI_EVT_ACL_PACKET_RECEIVED, acl_packet);
}

static void hci_packet_received_cb(hci_transport_packet_type_t packet_type, void *param)
{
    if(packet_type == HCI_TRANSPORT_PACKET_EVENT) {
        hci_event_packet_handler(param);
    }
    else if(packet_type == HCI_TRANSPORT_PACKET_ACL) {
        hci_acl_packet_handler(param);
    }
    hci_context.transport->packet_receive(hci_context.reveive_buffer, hci_packet_received_cb, &hci_context.reveive_buffer[HCI_TRANSPORT_HEADER_LEN]);
}

void hci_cmd_send_req(hci_cmd_send_node_t *node)
{
    add_node_to_tail(&hci_context.cmd_list, (node_t *)node);
    hci_try_to_send_next_cmd();
}

void hci_acl_send_req(hci_acl_send_node_t *node)
{
    add_node_to_tail(&hci_context.acl_list, (node_t *)node);
    hci_try_to_send_next_acl();
}

void hci_evt_handler_register(hci_evt_handler_node_t *handler_node)
{
    add_node_to_tail(&hci_context.handler_list, (node_t *)handler_node);
}

void hci_evt_handler_unregister(hci_evt_handler_node_t *handler_node)
{
    remove_node_form_list(&hci_context.handler_list, (node_t *)handler_node);
}

void hci_connection_resource_add(hci_connection_resource_t *resource)
{
    add_node_to_tail(&hci_context.connection_resource_list, (node_t *)resource);
}

void hci_init(transport_type_t transport_type)
{
    if(transport_type == TRANSPORT_H4) {
        hci_cmd_packet_t *cmd_packet = (hci_cmd_packet_t *)&hci_context.send_buffer[HCI_TRANSPORT_HEADER_LEN];

        hci_context.transport = &hci_transport_h4;
        hci_context.transport->init();
        // reset controller
        hci_context.state = HCI_STATE_INITIALIZING;
        cmd_packet->header.OpCode = HCI_RESET_OPCODE;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_Reset_t);
        hci_context.transport->packet_send(HCI_TRANSPORT_PACKET_CMD, hci_context.send_buffer, NULL, NULL);
        // receice packet form controller
        hci_context.transport->packet_receive(hci_context.reveive_buffer, hci_packet_received_cb, &hci_context.reveive_buffer[HCI_TRANSPORT_HEADER_LEN]);
    }
    else {
        DBG_WPRINTF("hci_init: transport_type=%x unknow!!!\n", transport_type);
    }
}
