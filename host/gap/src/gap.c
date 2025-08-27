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
        memcpy(gap_context.public_device_address, events_param->opened.public_device_address, sizeof(gap_context.public_device_address));
        gap_call_evt_handler(GAP_EVT_OPENED, NULL);
        gap_try_to_process_next_req();
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        if(events_param->event_packet_received.header.Event_Code == HCI_META_EVENT_CODE) {
            if((events_param->event_packet_received.Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_CONNECTION_COMPLETE_SUBEVENT_CODE)
                || (events_param->event_packet_received.Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE)
                || (events_param->event_packet_received.Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_SUBEVENT_CODE)) {
                // 保存CONNECTION_COMPLETE信息
                memcpy(&gap_context.tmp_data, &events_param->event_packet_received.Event_Parameter, sizeof(hci_event_packet_header_t) + events_param->event_packet_received.header.Parameter_Total_Length);
            }
            else if(events_param->event_packet_received.Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ADVERTISING_SET_TERMINATED_SUBEVENT_CODE) {
                HCI_LE_Advertising_Set_Terminated_t *HCI_LE_Advertising_Set_Terminated = &events_param->event_packet_received.Event_Parameter.HCI_LE_Advertising_Set_Terminated;
                gap_peripheral_context_t *peripheral_context = gap_peripheral_context_get_by_advertising_handle(HCI_LE_Advertising_Set_Terminated->Advertising_Handle);
                if(peripheral_context) {
                    if(HCI_LE_Advertising_Set_Terminated->Status == BT_ERROR_CODE_SUCCESS) {
                        uint8_t zero_array[6] = {0};
                        if(gap_context.tmp_data.HCI_LE_Meta_event.Subevent_Code == HCI_LE_CONNECTION_COMPLETE_SUBEVENT_CODE) {
                            if(gap_context.tmp_data.HCI_LE_Connection_Complete.Status == BT_ERROR_CODE_SUCCESS) {
                                peripheral_context->state = GAP_PERIPHERAL_STATE_CONNECTED;
                                peripheral_context->Connection_Handle = gap_context.tmp_data.HCI_LE_Connection_Complete.Connection_Handle;
                                DBG_IPRINTF("Connection_Handle=0x%x\r\n", peripheral_context->Connection_Handle);
                                peripheral_context->local_device_address_type = 0;  // Public Device Address
                                memcpy(peripheral_context->local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                                peripheral_context->peer_device_address_type = gap_context.tmp_data.HCI_LE_Connection_Complete.Peer_Address_Type;
                                memcpy(peripheral_context->peer_device_address, gap_context.tmp_data.HCI_LE_Connection_Complete.Peer_Address, sizeof(peripheral_context->peer_device_address));
                                // GAP_EVT_PERIPHERAL_CONNECTED event
                                gap_context.evt_param.peripheral_connected.peripheral_handle = (gap_handle_t)peripheral_context;
                                gap_context.evt_param.peripheral_connected.Connection_Handle = peripheral_context->Connection_Handle;
                                gap_context.evt_param.peripheral_connected.local_device_address_type = peripheral_context->local_device_address_type;
                                memcpy(gap_context.evt_param.peripheral_connected.local_device_address, gap_context.public_device_address, sizeof(peripheral_context->local_device_address));
                                gap_context.evt_param.peripheral_connected.peer_device_address_type = peripheral_context->peer_device_address_type;
                                memcpy(gap_context.evt_param.peripheral_connected.peer_device_address, peripheral_context->peer_device_address, sizeof(peripheral_context->peer_device_address));
                                gap_call_evt_handler(GAP_EVT_PERIPHERAL_CONNECTED, &gap_context.evt_param.peripheral_connected);
                            }
                        }
                        else if(gap_context.tmp_data.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE) {
                            if(gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v1.Status == BT_ERROR_CODE_SUCCESS) {
                                peripheral_context->state = GAP_PERIPHERAL_STATE_CONNECTED;
                                peripheral_context->Connection_Handle = gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v1.Connection_Handle;
                                if(memcmp(gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v1.Local_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                                    // the Controller generated a resolvable private address for the local device using a non-zero local IRK. Core5.4 P2252
                                    peripheral_context->local_device_address_type = 1;  // Random Device Address
                                    memcpy(peripheral_context->local_device_address, gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v1.Local_Resolvable_Private_Address, sizeof(peripheral_context->local_device_address));
                                }
                                else if(peripheral_context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_PUBLIC){
                                    // Own_Address_Type == 0x00: Public Device Address
                                    // Own_Address_Type == 0x02: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the public address.
                                    peripheral_context->local_device_address_type = 0;  // Public Device Address
                                    memcpy(peripheral_context->local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                                }
                                else if(peripheral_context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
                                    // Own_Address_Type == 0x01: Random Device Address
                                    // Own_Address_Type == 0x03: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the random address from LE_Set_Advertising_Set_Random_Address.
                                    peripheral_context->local_device_address_type = 1;  // Randon Device Address
                                    memcpy(peripheral_context->local_device_address, peripheral_context->random_address_to_use, sizeof(peripheral_context->random_address_to_use));
                                }
                                if(memcmp(gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v1.Peer_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                                    // Resolvable Private Address being used by the peer device for this connection. This is only valid for Peer_Address_Type 0x02 and 0x03. For other Peer_Address_Type values, the Controller shall return all zeros.
                                    peripheral_context->peer_device_address_type = 1; // Random Device Address
                                    memcpy(peripheral_context->peer_device_address, gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v1.Peer_Resolvable_Private_Address, sizeof(peripheral_context->peer_device_address));
                                }
                                else {
                                    peripheral_context->peer_device_address_type = gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v1.Peer_Address_Type;
                                    memcpy(peripheral_context->peer_device_address, gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v1.Peer_Address, sizeof(peripheral_context->peer_device_address));
                                }
                                // GAP_EVT_PERIPHERAL_CONNECTED event
                                gap_context.evt_param.peripheral_connected.peripheral_handle = (gap_handle_t)peripheral_context;
                                gap_context.evt_param.peripheral_connected.Connection_Handle = peripheral_context->Connection_Handle;
                                gap_context.evt_param.peripheral_connected.local_device_address_type = peripheral_context->local_device_address_type;
                                memcpy(gap_context.evt_param.peripheral_connected.local_device_address, gap_context.public_device_address, sizeof(peripheral_context->local_device_address));
                                gap_context.evt_param.peripheral_connected.peer_device_address_type = peripheral_context->peer_device_address_type;
                                memcpy(gap_context.evt_param.peripheral_connected.peer_device_address, peripheral_context->peer_device_address, sizeof(peripheral_context->peer_device_address));
                                gap_call_evt_handler(GAP_EVT_PERIPHERAL_CONNECTED, &gap_context.evt_param.peripheral_connected);
                            }
                        }
                        else if(gap_context.tmp_data.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_SUBEVENT_CODE) {
                            if(gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v2.Status == BT_ERROR_CODE_SUCCESS) {
                                peripheral_context->state = GAP_PERIPHERAL_STATE_CONNECTED;
                                peripheral_context->Connection_Handle = gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v2.Connection_Handle;
                                if(memcmp(gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v2.Local_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                                    // the Controller generated a resolvable private address for the local device using a non-zero local IRK. Core5.4 P2252
                                    peripheral_context->local_device_address_type = 1;  // Random Device Address
                                    memcpy(peripheral_context->local_device_address, gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v2.Local_Resolvable_Private_Address, sizeof(peripheral_context->local_device_address));
                                }
                                else if(peripheral_context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
                                    // Own_Address_Type == 0x00: Public Device Address
                                    // Own_Address_Type == 0x02: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the public address.
                                    peripheral_context->local_device_address_type = 0;  // Public Device Address
                                    memcpy(peripheral_context->local_device_address, gap_context.public_device_address, sizeof(gap_context.public_device_address));
                                }
                                else if(peripheral_context->address_generation_mode == GAP_ADDRESS_GENERATION_MODE_RANDOM) {
                                    // Own_Address_Type == 0x01: Random Device Address
                                    // Own_Address_Type == 0x03: Controller generates the Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the random address from LE_Set_Advertising_Set_Random_Address.
                                    peripheral_context->local_device_address_type = 1;  // Randon Device Address
                                    memcpy(peripheral_context->local_device_address, peripheral_context->random_address_to_use, sizeof(peripheral_context->random_address_to_use));
                                }
                                if(memcmp(gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v2.Peer_Resolvable_Private_Address, zero_array, sizeof(zero_array))) {
                                    // Resolvable Private Address being used by the peer device for this connection. This is only valid for Peer_Address_Type 0x02 and 0x03. For other Peer_Address_Type values, the Controller shall return all zeros.
                                    peripheral_context->peer_device_address_type = 1; // Random Device Address
                                    memcpy(peripheral_context->peer_device_address, gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v2.Peer_Resolvable_Private_Address, sizeof(peripheral_context->peer_device_address));
                                }
                                else {
                                    peripheral_context->peer_device_address_type = gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v2.Peer_Address_Type;
                                    memcpy(peripheral_context->peer_device_address, gap_context.tmp_data.HCI_LE_Enhanced_Connection_Complete_v2.Peer_Address, sizeof(peripheral_context->peer_device_address));
                                }
                                // GAP_EVT_PERIPHERAL_CONNECTED event
                                gap_context.evt_param.peripheral_connected.peripheral_handle = (gap_handle_t)peripheral_context;
                                gap_context.evt_param.peripheral_connected.Connection_Handle = peripheral_context->Connection_Handle;
                                gap_context.evt_param.peripheral_connected.local_device_address_type = peripheral_context->local_device_address_type;
                                memcpy(gap_context.evt_param.peripheral_connected.local_device_address, gap_context.public_device_address, sizeof(peripheral_context->local_device_address));
                                gap_context.evt_param.peripheral_connected.peer_device_address_type = peripheral_context->peer_device_address_type;
                                memcpy(gap_context.evt_param.peripheral_connected.peer_device_address, peripheral_context->peer_device_address, sizeof(peripheral_context->peer_device_address));
                                gap_call_evt_handler(GAP_EVT_PERIPHERAL_CONNECTED, &gap_context.evt_param.peripheral_connected);
                            }
                        }
                    }
                }
            }
        }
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
        hci_connection_resource_add(&context->hci_connection_resource);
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