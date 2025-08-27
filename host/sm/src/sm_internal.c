#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "sm_internal.h"
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"

#define SM_IO_CAPABILITY_VALUE  (SM_IO_CAPABILITY_NO_INPUT_NO_OUTPUT)
#define SM_AUTHREQ_VALUE  (SM_AUTHREQ_FLAG_BONDING | SM_AUTHREQ_FLAG_MITM | SM_AUTHREQ_FLAG_SC | SM_AUTHREQ_FLAG_KEYPRESS | SM_AUTHREQ_FLAG_CT2)
#define SM_MAXIMUM_ENCRYPTION_KEY_SIZE_VALUE  (16)
#define SM_INITIATOR_KEY_DISTRIBUTION_VALUE  (SM_KEY_DISTRIBUTION_FLAG_ENCKEY | SM_KEY_DISTRIBUTION_FLAG_IDKEY | SM_KEY_DISTRIBUTION_FLAG_SIGNKEY | SM_KEY_DISTRIBUTION_FLAG_LINKKEY)
#define SM_RESPONDER_KEY_DISTRIBUTION_VALUE  (SM_KEY_DISTRIBUTION_FLAG_ENCKEY | SM_KEY_DISTRIBUTION_FLAG_IDKEY | SM_KEY_DISTRIBUTION_FLAG_SIGNKEY | SM_KEY_DISTRIBUTION_FLAG_LINKKEY)

uint8_t SM_IR_Inv[16] = {"qjqadams123456IR"};
uint8_t SM_ER_Inv[16] = {"qjqadams123456ER"};
uint8_t SM_Local_IRK_Inv[16] = {0};
uint8_t SM_Local_Private_Key_Inv[32] = {"qjqadams12345671234567PrivateKey"};
uint8_t SM_Local_Public_Key_Inv[64] = {0};

sm_context_t sm_context = {0};

static sm_key_generation_method_t secure_connection_key_generation_method_map[5][5] = {  // responder io   initiator io
    {SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY},
    {SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_NUMERIC_COMPARISON, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_NUMERIC_COMPARISON},
    {SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY},
    {SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS},
    {SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_NUMERIC_COMPARISON, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_NUMERIC_COMPARISON},
};
static sm_key_generation_method_t legacy_key_generation_method_map[5][5] = {  // responder io   initiator io
    {SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY},
    {SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY},
    {SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY},
    {SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_JUST_WORKS},
    {SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY, SM_KEY_GENERATION_METHOD_JUST_WORKS, SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY},
};

void sm_l2cap_req_cb(void *original_param, l2cap_req_result_t *result);

sm_connection_resource_t *sm_connection_resource_get(gap_handle_t gap_handle)
{
    sm_connection_resource_t *resource = (sm_connection_resource_t *)sm_context.resource_list;

    while(resource) {
        if(resource->gap_handle == gap_handle) {
            return resource;
        }
        resource = (sm_connection_resource_t *)resource->next;
    }
    return NULL;
}

sm_connection_resource_t *sm_connection_resource_get_by_connection_handle(uint16_t Connection_Handle)
{
    sm_connection_resource_t *resource = (sm_connection_resource_t *)sm_context.resource_list;

    while(resource) {
        if(resource->Connection_Handle == Connection_Handle) {
            return resource;
        }
        resource = (sm_connection_resource_t *)resource->next;
    }
    return NULL;
}

void sm_hci_evt_handle(hci_evt_id_t evt_id, hci_evt_param_t *evt_param, void *original_param)
{
    if(evt_id == HCI_EVT_OPENED) {
        DBG_IPRINTF("sm_hci_evt_handle\n");
    }
    else if(evt_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        if(evt_param->event_packet_received.header.Event_Code == HCI_META_EVENT_CODE) {
            if(evt_param->event_packet_received.Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_LONG_TERM_KEY_REQUEST_SUBEVENT_CODE) {
                sm_connection_resource_t *resource = sm_connection_resource_get_by_connection_handle(evt_param->event_packet_received.Event_Parameter.HCI_LE_Long_Term_Key_Request.Connection_Handle);
                if(resource) {
                    HCI_LE_Long_Term_Key_Request_Reply_t *HCI_LE_Long_Term_Key_Request_Reply = (HCI_LE_Long_Term_Key_Request_Reply_t *)resource->send_buffer;
                    resource->hci_cmd_send_node.cb = NULL;
                    resource->hci_cmd_send_node.original_param = NULL;
                    resource->hci_cmd_send_node.header.OpCode = HCI_LE_LONG_TERM_KEY_REQUEST_REPLY;
                    resource->hci_cmd_send_node.header.Parameter_Total_Length = sizeof(HCI_LE_Long_Term_Key_Request_Reply_t);
                    HCI_LE_Long_Term_Key_Request_Reply->Connection_Handle = resource->Connection_Handle;
                    byte_order_convert(HCI_LE_Long_Term_Key_Request_Reply->Long_Term_Key, resource->LTK_Inv, sizeof(resource->LTK_Inv));
                    resource->hci_cmd_send_node.Data0 = (uint8_t *)HCI_LE_Long_Term_Key_Request_Reply;
                    resource->hci_cmd_send_node.Data0_Len = sizeof(HCI_LE_Long_Term_Key_Request_Reply_t);
                    resource->hci_cmd_send_node.Data1 = NULL;
                    resource->hci_cmd_send_node.Data1_Len = 0;
                    DBG_IPRINTF("Connection_Handle=0x%x\r\n", HCI_LE_Long_Term_Key_Request_Reply->Connection_Handle);
                    hci_cmd_send_req(&resource->hci_cmd_send_node);
                }
            }
        }
        else if(evt_param->event_packet_received.header.Event_Code == HCI_ENCRYPTION_CHANGE_V1_CODE) {
            sm_connection_resource_t *resource = sm_connection_resource_get_by_connection_handle(evt_param->event_packet_received.Event_Parameter.HCI_Encryption_Change_v1.Connection_Handle);
            sm_cmd_t *send_pdu = (sm_cmd_t *)resource->send_buffer;
            uint16_t send_pdu_len = 0;
            DBG_IPRINTF("resource=0x%x Status=0x%x Encryption_Enabled=0x%x state=0x%x role=0x%x\r\n", resource, evt_param->event_packet_received.Event_Parameter.HCI_Encryption_Change_v1.Status, evt_param->event_packet_received.Event_Parameter.HCI_Encryption_Change_v1.Encryption_Enabled, resource->state, resource->role);
            if(resource && !evt_param->event_packet_received.Event_Parameter.HCI_Encryption_Change_v1.Status && evt_param->event_packet_received.Event_Parameter.HCI_Encryption_Change_v1.Encryption_Enabled) {
                if(resource->state == SM_CONNECTION_STATE_AUTHENTICATING_AND_ENCRYPTING) {
                    resource->state = SM_CONNECTION_STATE_TRANSPORT_SPECIFIC_KEY_DISTRIBUTION;
                    if(resource->role == SM_ROLE_RESPONDER) {
                        uint8_t Responder_Key_Distribution = resource->initiator_feature.Responder_Key_Distribution & resource->responder_feature.Responder_Key_Distribution & (SM_KEY_DISTRIBUTION_FLAG_SIGNKEY | SM_KEY_DISTRIBUTION_FLAG_IDKEY);
                        uint8_t Initiator_Key_Distribution = resource->initiator_feature.Initiator_Key_Distribution & resource->responder_feature.Initiator_Key_Distribution & (SM_KEY_DISTRIBUTION_FLAG_SIGNKEY | SM_KEY_DISTRIBUTION_FLAG_IDKEY);
                        uint8_t AuthReq = resource->initiator_feature.AuthReq & resource->responder_feature.AuthReq;
                        if(Responder_Key_Distribution & SM_KEY_DISTRIBUTION_FLAG_IDKEY) {
                            resource->state_context.transport_specific_key_distribution.waiting_send_code = SM_IDENTITY_ADDRESS_INFORMATION_CODE;
                            send_pdu->Code = SM_IDENTITY_INFORMATION_CODE;
                            byte_order_convert(send_pdu->parameters.identity_information.Identity_Resolving_Key, SM_Local_IRK_Inv, sizeof(SM_Local_IRK_Inv));
                            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.identity_information);
                            resource->l2cap_req_node.id = L2CAP_REQ_SEND;
                            resource->l2cap_req_node.param.send.channel_handle = resource->channel_handle;
                            resource->l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                            resource->l2cap_req_node.param.send.len = send_pdu_len;
                            resource->l2cap_req_node.cb = sm_l2cap_req_cb;
                            resource->l2cap_req_node.original_param = resource;
                            l2cap_req(&resource->l2cap_req_node);
                        }
                        if(!Responder_Key_Distribution && !Initiator_Key_Distribution && ((AuthReq & SM_AUTHREQ_FLAG_BONDING_MASK) == SM_AUTHREQ_FLAG_BONDING)) {
                            resource->state = SM_CONNECTION_STATE_SECURITY_ESTABLISHED;
                            //TODO: 绑定 
                        }
                    }
                }
            }
        }
    }
}

void sm_gap_evt_handle(gap_evt_id_t evt_id, gap_evt_param_t *evt_param, void *original_param)
{
    sm_connection_resource_t *resource = NULL;

    if(evt_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        resource = sm_connection_resource_get(evt_param->peripheral_connected.peripheral_handle);
        resource->role = SM_ROLE_RESPONDER;
        resource->Connection_Handle = evt_param->peripheral_connected.Connection_Handle;
        resource->initiator_address_type = evt_param->peripheral_connected.peer_device_address_type;
        memcpy(resource->initiator_address, evt_param->peripheral_connected.peer_device_address, sizeof(resource->initiator_address));
        resource->responder_address_type = evt_param->peripheral_connected.local_device_address_type;
        memcpy(resource->responder_address, evt_param->peripheral_connected.local_device_address, sizeof(resource->responder_address));
        DBG_IPRINTF("Connection_Handle=0x%x initiator: %x %x:%x:%x:%x:%x:%x  responder: %x %x:%x:%x:%x:%x:%x role=0x%x resource=0x%x\n"
            , resource->Connection_Handle
            , resource->initiator_address_type, resource->initiator_address[5], resource->initiator_address[4], resource->initiator_address[3], resource->initiator_address[2], resource->initiator_address[1], resource->initiator_address[0]
            , resource->responder_address_type, resource->responder_address[5], resource->responder_address[4], resource->responder_address[3], resource->responder_address[2], resource->responder_address[1], resource->responder_address[0]
            , resource->role, resource);
    }
}

void sm_l2cap_channel_connected_cb(void *original_param, uint16_t send_mtu, uint16_t receive_mtu)
{
    sm_connection_resource_t *resource = original_param;
    uint8_t r_inv[2] = {0};
    uint8_t i = 0;

    DBG_IPRINTF("sm_l2cap_channel_connected_cb: send_mtu=0x%x receive_mtu=0x%x\n", send_mtu, receive_mtu);
    for(i = 0; i < 4; i++) {
        *(uint32_t *)&resource->DIV_Inv[4*i] = (uint32_t)rand();
    }
    // CSRK = d1(ER, DIV, 1)
    r_inv[0] = 0x0;
    r_inv[1] = 0x1;
    bt_crypto_d1(SM_ER_Inv, resource->DIV_Inv, r_inv, resource->CSRK_Inv);
    resource->state = SM_CONNECTION_STATE_OPENED;
}

void sm_l2cap_req_cb(void *original_param, l2cap_req_result_t *result)
{
    sm_connection_resource_t *resource = original_param;
    sm_cmd_t *send_pdu = (sm_cmd_t *)resource->send_buffer;
    uint16_t send_pdu_len = 0;
    uint8_t i = 0;

    
    if(resource->state == SM_CONNECTION_STATE_AUTHENTICATING_AND_ENCRYPTING) {
        if(resource->state_context.authenticating_and_encrypting.waiting_send_code == SM_PAIRING_CONFIRM_CODE) {
            // 2b. Select Random Nb
            for(i = 0; i < 4; i++) {
                *(uint32_t *)&resource->Nb_Inv[4*i] = (uint32_t)rand();
            }
            bt_crypto_f4(SM_Local_Public_Key_Inv, resource->Remote_Public_Key_Inv, resource->Nb_Inv, 0, resource->Cb_Inv);
            send_pdu->Code = SM_PAIRING_CONFIRM_CODE;
            byte_order_convert(send_pdu->parameters.pairing_confirm.Confirm_Value, resource->Cb_Inv, sizeof(resource->Cb_Inv));
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_confirm);
            resource->l2cap_req_node.id = L2CAP_REQ_SEND;
            resource->l2cap_req_node.param.send.channel_handle = resource->channel_handle;
            resource->l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
            resource->l2cap_req_node.param.send.len = send_pdu_len;
            resource->l2cap_req_node.cb = NULL;
            resource->l2cap_req_node.original_param = NULL;
            l2cap_req(&resource->l2cap_req_node);
        }
    }
    else if(resource->state == SM_CONNECTION_STATE_TRANSPORT_SPECIFIC_KEY_DISTRIBUTION) {
        uint8_t Responder_Key_Distribution = resource->initiator_feature.Responder_Key_Distribution & resource->responder_feature.Responder_Key_Distribution & (SM_KEY_DISTRIBUTION_FLAG_SIGNKEY | SM_KEY_DISTRIBUTION_FLAG_IDKEY);
        uint8_t Initiator_Key_Distribution = resource->initiator_feature.Initiator_Key_Distribution & resource->responder_feature.Initiator_Key_Distribution & (SM_KEY_DISTRIBUTION_FLAG_SIGNKEY | SM_KEY_DISTRIBUTION_FLAG_IDKEY);
        uint8_t AuthReq = resource->initiator_feature.AuthReq & resource->responder_feature.AuthReq;
        if(resource->state_context.transport_specific_key_distribution.waiting_send_code == SM_IDENTITY_ADDRESS_INFORMATION_CODE) {
            if(Responder_Key_Distribution & SM_KEY_DISTRIBUTION_FLAG_SIGNKEY) {
                resource->state_context.transport_specific_key_distribution.waiting_send_code = SM_SIGNING_INFORMATION_CODE;
            }
            send_pdu->Code = SM_IDENTITY_ADDRESS_INFORMATION_CODE;
            send_pdu->parameters.identity_address_information.AddrType = resource->responder_address_type;
            byte_order_convert(send_pdu->parameters.identity_address_information.BD_ADDR, resource->responder_address, sizeof(resource->responder_address));
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.identity_address_information);
            resource->l2cap_req_node.id = L2CAP_REQ_SEND;
            resource->l2cap_req_node.param.send.channel_handle = resource->channel_handle;
            resource->l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
            resource->l2cap_req_node.param.send.len = send_pdu_len;
            resource->l2cap_req_node.cb = sm_l2cap_req_cb;
            resource->l2cap_req_node.original_param = resource;
            l2cap_req(&resource->l2cap_req_node);
            // IRK和ID Addr已经分发，bit0、bit1清除
            Responder_Key_Distribution >>= 2;
        }
        else if(resource->state_context.transport_specific_key_distribution.waiting_send_code == SM_SIGNING_INFORMATION_CODE) {
            send_pdu->Code = SM_SIGNING_INFORMATION_CODE;
            byte_order_convert(send_pdu->parameters.signing_information.Signature_Key, resource->CSRK_Inv, sizeof(resource->CSRK_Inv));
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.signing_information);
            resource->l2cap_req_node.id = L2CAP_REQ_SEND;
            resource->l2cap_req_node.param.send.channel_handle = resource->channel_handle;
            resource->l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
            resource->l2cap_req_node.param.send.len = send_pdu_len;
            resource->l2cap_req_node.cb = NULL;
            resource->l2cap_req_node.original_param = NULL;
            l2cap_req(&resource->l2cap_req_node);
            // CSRK已经分发，bit0、bit1、bit2清除
            Responder_Key_Distribution >>= 3;
        }
        if(!Responder_Key_Distribution && !Initiator_Key_Distribution && ((AuthReq & SM_AUTHREQ_FLAG_BONDING_MASK) == SM_AUTHREQ_FLAG_BONDING)) {
            resource->state = SM_CONNECTION_STATE_SECURITY_ESTABLISHED;
            //TODO: 绑定 
        }
    }
}

void sm_l2cap_channel_received_cb(void *original_param, uint8_t *data, uint16_t data_len)
{
    sm_cmd_t *received_pdu = (sm_cmd_t *)data;
    // uint16_t received_pdu_len = data_len;
    sm_connection_resource_t *resource = original_param;
    sm_cmd_t *send_pdu = NULL;
    uint16_t send_pdu_len = 0;

    DBG_IPRINTF("Code=0x%x role=0x%x resource=0x%x\n", received_pdu->Code, resource->role, resource);
    send_pdu = (sm_cmd_t *)resource->send_buffer;
    if((resource->role == SM_ROLE_RESPONDER)) {
        if ((resource->state == SM_CONNECTION_STATE_OPENED) && (received_pdu->Code == SM_PAIRING_REQUEST_CODE)) {
            resource->state = SM_CONNECTION_STATE_PAIRING_FEATURE_EXCHANGE;
            send_pdu->Code = SM_PAIRING_RESPONSE_CODE;
            send_pdu->parameters.pairing_response.IO_Capability = SM_IO_CAPABILITY_VALUE;
            send_pdu->parameters.pairing_response.OOB_data_flag = 0x00;  // OOB id not supported.
            send_pdu->parameters.pairing_response.AuthReq = SM_AUTHREQ_VALUE;
            send_pdu->parameters.pairing_response.Maximum_Encryption_Key_Size = SM_MAXIMUM_ENCRYPTION_KEY_SIZE_VALUE;
            send_pdu->parameters.pairing_response.Initiator_Key_Distribution = SM_INITIATOR_KEY_DISTRIBUTION_VALUE;
            send_pdu->parameters.pairing_response.Responder_Key_Distribution = SM_RESPONDER_KEY_DISTRIBUTION_VALUE;
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_response);
            resource->l2cap_req_node.id = L2CAP_REQ_SEND;
            resource->l2cap_req_node.param.send.channel_handle = resource->channel_handle;
            resource->l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
            resource->l2cap_req_node.param.send.len = send_pdu_len;
            resource->l2cap_req_node.cb = NULL;
            resource->l2cap_req_node.original_param = NULL;
            // save feature
            memcpy(&resource->initiator_feature, &received_pdu->parameters.pairing_request, sizeof(resource->initiator_feature));
            memcpy(&resource->responder_feature, &send_pdu->parameters.pairing_response, sizeof(resource->responder_feature));
            // Determine pairing mode
            if((resource->initiator_feature.AuthReq & SM_AUTHREQ_FLAG_SC_MASK) && (resource->responder_feature.AuthReq & SM_AUTHREQ_FLAG_SC_MASK)) {
                // LE Secure Connections pairing
                resource->pairing_mode = SM_PAIRING_MODE_SC;
            }
            else {
                // LE legacy pairing
                resource->pairing_mode = SM_PAIRING_MODE_LEGACY;
            }
            // Determine key generation method
            if(resource->pairing_mode == SM_PAIRING_MODE_SC) {
                if(resource->initiator_feature.OOB_data_flag || resource->responder_feature.OOB_data_flag) {
                    // Use OOB
                    DBG_EPRINTF("OOB is not supported.");
                    // TODO: send pairing failed
                }
                else if(!(resource->initiator_feature.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK) && !(resource->responder_feature.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK)) {
                    // Use Just Works
                    resource->key_generation_method = SM_KEY_GENERATION_METHOD_JUST_WORKS;
                }
                else {
                    // Use IO Capabilities
                    resource->key_generation_method = secure_connection_key_generation_method_map[resource->responder_feature.IO_Capability][resource->initiator_feature.IO_Capability];
                }
            }
            else {
                if(resource->initiator_feature.OOB_data_flag && resource->responder_feature.OOB_data_flag) {
                    // Use OOB
                    DBG_EPRINTF("OOB is not supported.");
                    // TODO: send pairing failed
                }
                else if(!(resource->initiator_feature.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK) && !(resource->responder_feature.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK)) {
                    // Use Just Works
                    resource->key_generation_method = SM_KEY_GENERATION_METHOD_JUST_WORKS;
                }
                else {
                    // Use IO Capabilities
                    resource->key_generation_method = legacy_key_generation_method_map[resource->responder_feature.IO_Capability][resource->initiator_feature.IO_Capability];
                }
            }
            l2cap_req(&resource->l2cap_req_node);
        }
        else if ((resource->state == SM_CONNECTION_STATE_PAIRING_FEATURE_EXCHANGE) && (resource->pairing_mode == SM_PAIRING_MODE_SC) && (received_pdu->Code == SM_PAIRING_PUBLIC_KEY_CODE)) {
            resource->state = SM_CONNECTION_STATE_AUTHENTICATING_AND_ENCRYPTING;
            resource->state_context.authenticating_and_encrypting.waiting_send_code = SM_PAIRING_CONFIRM_CODE;
            byte_order_convert(resource->Remote_Public_Key_Inv, received_pdu->parameters.pairing_public_key.Public_Key_X, sizeof(received_pdu->parameters.pairing_public_key.Public_Key_X));
            byte_order_convert(resource->Remote_Public_Key_Inv + sizeof(received_pdu->parameters.pairing_public_key.Public_Key_X), received_pdu->parameters.pairing_public_key.Public_Key_Y, sizeof(received_pdu->parameters.pairing_public_key.Public_Key_Y));
            send_pdu->Code = SM_PAIRING_PUBLIC_KEY_CODE;
            byte_order_convert(send_pdu->parameters.pairing_public_key.Public_Key_X, SM_Local_Public_Key_Inv, sizeof(send_pdu->parameters.pairing_public_key.Public_Key_X));
            byte_order_convert(send_pdu->parameters.pairing_public_key.Public_Key_Y, SM_Local_Public_Key_Inv + sizeof(send_pdu->parameters.pairing_public_key.Public_Key_X), sizeof(send_pdu->parameters.pairing_public_key.Public_Key_Y));
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_public_key);
            resource->l2cap_req_node.id = L2CAP_REQ_SEND;
            resource->l2cap_req_node.param.send.channel_handle = resource->channel_handle;
            resource->l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
            resource->l2cap_req_node.param.send.len = send_pdu_len;
            resource->l2cap_req_node.cb = sm_l2cap_req_cb;
            resource->l2cap_req_node.original_param = resource;
            l2cap_req(&resource->l2cap_req_node);
        }
        else if((resource->state == SM_CONNECTION_STATE_AUTHENTICATING_AND_ENCRYPTING) && ((resource->key_generation_method == SM_KEY_GENERATION_METHOD_JUST_WORKS) || (resource->key_generation_method == SM_KEY_GENERATION_METHOD_NUMERIC_COMPARISON))) {
            if(received_pdu->Code == SM_PAIRING_RANDOM_CODE) {
                // save Na
                byte_order_convert(resource->Na_Inv, received_pdu->parameters.pairing_random.Random_value, sizeof(resource->Na_Inv));
                send_pdu->Code = SM_PAIRING_RANDOM_CODE;
                byte_order_convert(send_pdu->parameters.pairing_random.Random_value, resource->Nb_Inv, sizeof(resource->Nb_Inv));
                send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_confirm);
                resource->l2cap_req_node.id = L2CAP_REQ_SEND;
                resource->l2cap_req_node.param.send.channel_handle = resource->channel_handle;
                resource->l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                resource->l2cap_req_node.param.send.len = send_pdu_len;
                resource->l2cap_req_node.cb = NULL;
                resource->l2cap_req_node.original_param = NULL;
                l2cap_req(&resource->l2cap_req_node);
            }
            else if(received_pdu->Code == SM_PAIRING_DHKEY_CHECK_CODE) {
                const struct uECC_Curve_t *curve = uECC_secp256r1();
                uint8_t BD_ADDR_C_Inv[7] = {0};
                uint8_t BD_ADDR_P_Inv[7] = {0};
                uint8_t tmp[32] = {0};
                uint8_t r_inv[16] = {0};
                uint8_t iocap_inv[3] = {0};
                uint8_t Local_Ea_Inv[16] = {0};

                bt_crypto_g2(resource->Remote_Public_Key_Inv, SM_Local_Public_Key_Inv, resource->Na_Inv, resource->Nb_Inv, tmp);
                DBG_IPRINTF("Vb: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n", tmp[0], tmp[1], tmp[2], tmp[3], tmp[4], tmp[5]);
                // TODO: report Vb to upper layer
                // Compute the DHKey
                uECC_shared_secret(resource->Remote_Public_Key_Inv, SM_Local_Private_Key_Inv, resource->DHKey_Inv, curve);
                // Compute the LTK and MacKey
                // The least significant bit in the most significant octet in both BD_ADDR_C and BD_ADDR_P is set to 1 if the address 
                // is a random address and set to 0 if the address is a public address. The 7 most significant bits of the most significant 
                // octet in both BD_ADDR_C and BD_ADDR_P are set to 0. (core5.4 P1555)
                BD_ADDR_C_Inv[0] = resource->initiator_address_type;
                byte_order_convert(BD_ADDR_C_Inv + 1, resource->initiator_address, sizeof(resource->initiator_address));
                BD_ADDR_P_Inv[0] = resource->responder_address_type;
                byte_order_convert(BD_ADDR_P_Inv + 1, resource->responder_address, sizeof(resource->responder_address));
                // MacKey || LTK = f5(DHKey, Nc, Np, BD_ADDR_C, BD_ADDR_P)
                bt_crypto_f5(resource->DHKey_Inv, resource->Na_Inv, resource->Nb_Inv, BD_ADDR_C_Inv, BD_ADDR_P_Inv, tmp);
                memcpy(resource->MacKey_Inv, tmp, sizeof(resource->MacKey_Inv));
                memcpy(resource->LTK_Inv, tmp + sizeof(resource->MacKey_Inv), sizeof(resource->LTK_Inv));
                //calculate DHKey Check value Ea, Ea = f6(MacKey, Na, Nb, 0, IOcapA, A, B)
                byte_order_convert(iocap_inv, (uint8_t *)&resource->initiator_feature, sizeof(iocap_inv));
                bt_crypto_f6(resource->MacKey_Inv, resource->Na_Inv, resource->Nb_Inv, r_inv, iocap_inv, BD_ADDR_C_Inv, BD_ADDR_P_Inv, Local_Ea_Inv);
                byte_order_convert(tmp, Local_Ea_Inv, sizeof(Local_Ea_Inv));
                // check Ea
                if(!memcmp(tmp, received_pdu->parameters.pairing_dhkey_check.DHKey_Check, sizeof(received_pdu->parameters.pairing_dhkey_check.DHKey_Check))) {
                    //calculate DHKey Check value Ea, Ea = f6(MacKey, Na, Nb, rb, IOcapA, A, B)
                    byte_order_convert(iocap_inv, (uint8_t *)&resource->responder_feature, sizeof(iocap_inv));
                    bt_crypto_f6(resource->MacKey_Inv, resource->Nb_Inv, resource->Na_Inv, r_inv, iocap_inv, BD_ADDR_P_Inv, BD_ADDR_C_Inv, resource->Local_Eb_Inv);
                    send_pdu->Code = SM_PAIRING_DHKEY_CHECK_CODE;
                    byte_order_convert(send_pdu->parameters.pairing_dhkey_check.DHKey_Check, resource->Local_Eb_Inv, sizeof(resource->Local_Eb_Inv));
                    send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_dhkey_check);
                    resource->l2cap_req_node.id = L2CAP_REQ_SEND;
                    resource->l2cap_req_node.param.send.channel_handle = resource->channel_handle;
                    resource->l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                    resource->l2cap_req_node.param.send.len = send_pdu_len;
                    resource->l2cap_req_node.cb = NULL;
                    resource->l2cap_req_node.original_param = NULL;
                    l2cap_req(&resource->l2cap_req_node);   
                }
                else {
                    DBG_IPRINTF("DHKey checks fialed!!!\n");
                    // TODO: send fialed
                }
            }
        }
    }
}

// void sm_try_to_process_next_req(sm_connection_resource_t *resource)
// {
//     sm_req_t *req = NULL;
//     uint8_t req_valid = false;

//     if(!resource->req_in_process) {
//         req = (sm_req_t *)resource->req_list;
//         while(req && !req_valid) {
//             if(req->id == SM_REQ_REMOTE_ATTRIBUTE_WRITE) {
//                 if(resource->state == SM_CONNECTION_STATE_OPENED) {
//                     req_valid = true;  // 请求有效退出while
//                 }
//             }
//             req = (sm_req_t *)req->next;
//         }
//     }
// }