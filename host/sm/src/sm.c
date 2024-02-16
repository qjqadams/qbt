#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "l2cap_ui.h"
#include "hci_ui.h"
#include "sm_cmd.h"
#include "sm_common.h"
#include "byte_order_ui.h"
#include "gap_ui.h"
#include "fsm_ui.h"
#include "uECC.h"

#define MAX_NUM_SM_FSM  (4)
#define SM_CHANNEL_MTU  (65)  // LE Secure Connections is supported

typedef enum sm_role_e {
    SM_ROLE_NULL,
    SM_ROLE_INITIATOR,
    SM_ROLE_RESPONDER,
} sm_role_t;

typedef enum sm_state_s {
    SM_STATE_IDLE,
    SM_STATE_PAIRING_FEATURE_EXCHANGE,
    SM_STATE_AUTHENTICATING_AND_ENCRYPTING,
    SM_STATE_TRANSPORT_SPECIFIC_KEY_DISTRIBUTION,
    SM_STATE_SECURITY_RE_ESTABLISHED,
} sm_state_t;

// sm_state_pairing_feature_exchange_context_t;

typedef struct sm_state_authenticating_and_encrypting_param_s {
    sm_cmd_code_t sending_code;
} sm_state_authenticating_and_encrypting_param_t;

typedef union sm_state_context_u {
    // sm_state_pairing_feature_exchange_context_t responder_pairing_feature_exchange;
    sm_state_authenticating_and_encrypting_param_t authenticating_and_encrypting;
} sm_state_context_t;

typedef enum sm_indication_e {
    SM_IND_CMD_RECEIVED,
    SM_IND_L2CAP_CAN_SEND_NOW,
    SM_IND_HCI_EVENT_PACKET_RECEIVED,
} sm_indication_t;

typedef struct sm_ind_cmd_received_param_s {
    sm_cmd_t *sm_cmd;
} sm_ind_cmd_received_param_t;

typedef enum sm_pairing_mode_e {
    SM_PAIRING_MODE_LEGACY, // LE legacy pairing
    SM_PAIRING_MODE_SC,  // LE Secure Connections pairing
} sm_pairing_mode_t;

typedef struct sm_fsm_data_s {
    // TODO: uint8_t Logical_Link_type; // LE-U or ACL-U
    sm_role_t role;
    uint16_t Connection_Handle;
    uint16_t Channel_ID;
    fsm_t fsm;
    sm_state_context_t state_context;
    l2cap_channel_node_t channel;
    uint8_t channel_receive_buffer[SM_CHANNEL_MTU];
    uint8_t channel_send_buffer[SM_CHANNEL_MTU];
    l2cap_can_send_notification_node_t l2cap_notification_node;

    uint8_t Responder_AddrType;
    uint8_t Responder_BD_ADDR[6];
    uint8_t Initiator_AddrType;
    uint8_t Initiator_BD_ADDR[6];

    sm_pairing_request_parameter_t Initiator_feature;
    sm_pairing_response_parameter_t responder_feature;
    sm_pairing_mode_t pairing_mode;
    sm_key_generation_method_t key_generation_method;
} sm_fsm_data_t;
sm_fsm_data_t sm_fsm_datas[MAX_NUM_SM_FSM] = {0};

typedef struct sm_context_s {
    hci_events_handler_node_t hci_events_handler_node;
    gap_events_handler_node_t gap_events_handler_node;
    uint8_t IR_Inv[16];
    uint8_t ER_Inv[16];
    uint8_t Private_Key_Inv[32];
    uint8_t Public_Key_Inv[64];
    uint8_t IO_Capability;
    uint8_t AuthReq;
    uint8_t Maximum_Encryption_Key_Size;
    uint8_t Initiator_Key_Distribution;
    uint8_t Responder_Key_Distribution;
    uint8_t Local_BD_ADDR[6];  // public device address or static random device address
    uint8_t Local_AddrType;
} sm_context_t;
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

static void sm_state_idle_ind_cmd_received(sm_fsm_data_t *sm_fsm_data, sm_ind_cmd_received_param_t *sm_ind_param);
static void sm_state_pairing_feature_exchange_ind_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param);
static void sm_state_authenticating_and_encrypting_ind_cmd_received(sm_fsm_data_t *sm_fsm_data, sm_ind_cmd_received_param_t *sm_ind_param);
static void sm_state_authenticating_and_encrypting_ind_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param);

fsm_table_t sm_fsm_table[] = {
    {SM_STATE_IDLE, SM_IND_CMD_RECEIVED, (void *)sm_state_idle_ind_cmd_received},
    {SM_STATE_PAIRING_FEATURE_EXCHANGE, SM_IND_L2CAP_CAN_SEND_NOW, (void *)sm_state_pairing_feature_exchange_ind_l2cap_can_send_now},
    {SM_STATE_AUTHENTICATING_AND_ENCRYPTING, SM_IND_CMD_RECEIVED, (void *)sm_state_authenticating_and_encrypting_ind_cmd_received},
    {SM_STATE_AUTHENTICATING_AND_ENCRYPTING, SM_IND_L2CAP_CAN_SEND_NOW, (void *)sm_state_authenticating_and_encrypting_ind_l2cap_can_send_now},
};

static sm_fsm_data_t *sm_free_fsm_data_get(void)
{
    uint8_t i = 0;

    for(;i < MAX_NUM_SM_FSM; i++) {
        if(sm_fsm_datas[i].role == SM_ROLE_NULL) {
            return &sm_fsm_datas[i];
        }
    }
    DBG_EPRINTF("sm_free_fsm_data_get failed!!!\n");
    return NULL;
}

static sm_fsm_data_t *sm_fsm_data_find(uint16_t Connection_Handle, uint16_t Channel_ID)
{
    uint8_t i = 0;

    for(;i < MAX_NUM_SM_FSM; i++) {
        if((sm_fsm_datas[i].role != SM_ROLE_NULL)
            && (sm_fsm_datas[i].Connection_Handle == Connection_Handle)
            && (sm_fsm_datas[i].Channel_ID == Channel_ID)) {
            return &sm_fsm_datas[i];
        }
    }
    return NULL;
}

static void sm_fsm_data_free(sm_fsm_data_t *sm_fsm_data)
{
    if(sm_fsm_data) {
        sm_fsm_data->role = SM_ROLE_NULL;
    }
}

static void sm_l2cap_can_send_notification_cb(void *param)
{
    sm_fsm_data_t *sm_fsm_data = (sm_fsm_data_t *)param;

    fsm_indication(&sm_fsm_data->fsm, SM_IND_L2CAP_CAN_SEND_NOW, NULL);
}

static void sm_state_idle_ind_cmd_received(sm_fsm_data_t *sm_fsm_data, sm_ind_cmd_received_param_t *sm_ind_param)
{
    if((sm_fsm_data->role == SM_ROLE_RESPONDER) && (sm_ind_param->sm_cmd->Code == SM_PAIRING_REQUEST_CODE)) {
        memcpy(&sm_fsm_data->Initiator_feature, &sm_ind_param->sm_cmd->parameters.pairing_request, sizeof(sm_fsm_data->Initiator_feature));
        sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
        sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
        sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
        sm_fsm_data->l2cap_notification_node.cb_param = sm_fsm_data;
        l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);
        fsm_state_change(&sm_fsm_data->fsm, SM_STATE_PAIRING_FEATURE_EXCHANGE);
    }
}

static void sm_state_pairing_feature_exchange_ind_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param)
{
    if(sm_fsm_data->role == SM_ROLE_RESPONDER) {
        sm_cmd_t *send_pdu = (sm_cmd_t *)l2cap_send_buffer_get(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID);
        uint16_t send_pdu_len = 0;

        send_pdu->Code = SM_PAIRING_RESPONSE_CODE;
        send_pdu->parameters.pairing_response.IO_Capability = sm_context.IO_Capability;
        send_pdu->parameters.pairing_response.OOB_data_flag = 0x00;  // OOB id not supported.
        send_pdu->parameters.pairing_response.AuthReq = sm_context.AuthReq;
        send_pdu->parameters.pairing_response.Maximum_Encryption_Key_Size = sm_context.Maximum_Encryption_Key_Size;
        send_pdu->parameters.pairing_response.Initiator_Key_Distribution = sm_context.Initiator_Key_Distribution;
        send_pdu->parameters.pairing_response.Responder_Key_Distribution = sm_context.Responder_Key_Distribution;
        send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_response);
        // Determine pairing mode
        if((sm_fsm_data->Initiator_feature.AuthReq & SM_AUTHREQ_FLAG_SC_MASK) && (send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_SC_MASK)) {
            // LE Secure Connections pairing
            sm_fsm_data->pairing_mode = SM_PAIRING_MODE_SC;
        }
        else {
            // LE legacy pairing
            sm_fsm_data->pairing_mode = SM_PAIRING_MODE_LEGACY;
        }

        // Determine key generation method
        if(sm_fsm_data->pairing_mode == SM_PAIRING_MODE_SC) {
            if(sm_fsm_data->Initiator_feature.OOB_data_flag || send_pdu->parameters.pairing_response.OOB_data_flag) {
                // Use OOB
                DBG_EPRINTF("OOB is not supported.");
                // TODO: send pairing failed
            }
            else if(!(sm_fsm_data->Initiator_feature.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK) && !(send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK)) {
                // Use Just Works
                sm_fsm_data->key_generation_method = SM_KEY_GENERATION_METHOD_JUST_WORKS;
            }
            else {
                // Use IO Capabilities
                sm_fsm_data->key_generation_method = secure_connection_key_generation_method_map[send_pdu->parameters.pairing_response.IO_Capability][sm_fsm_data->Initiator_feature.IO_Capability];
            }
        }
        else {
            if(sm_fsm_data->Initiator_feature.OOB_data_flag && send_pdu->parameters.pairing_response.OOB_data_flag) {
                // Use OOB
                DBG_EPRINTF("OOB is not supported.");
                // TODO: send pairing failed
            }
            else if(!(sm_fsm_data->Initiator_feature.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK) && !(send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK)) {
                // Use Just Works
                sm_fsm_data->key_generation_method = SM_KEY_GENERATION_METHOD_JUST_WORKS;
            }
            else {
                // Use IO Capabilities
                sm_fsm_data->key_generation_method = legacy_key_generation_method_map[send_pdu->parameters.pairing_response.IO_Capability][sm_fsm_data->Initiator_feature.IO_Capability];
            }
        }

        // save feature of responder
        memcpy(&sm_fsm_data->responder_feature, &send_pdu->parameters.pairing_response, sizeof(sm_fsm_data->responder_feature));
        l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
        fsm_state_change(&sm_fsm_data->fsm, SM_STATE_AUTHENTICATING_AND_ENCRYPTING);
    }
}

static void sm_state_authenticating_and_encrypting_ind_cmd_received(sm_fsm_data_t *sm_fsm_data, sm_ind_cmd_received_param_t *sm_ind_param)
{
    if(sm_fsm_data->role == SM_ROLE_RESPONDER) {
        if(sm_ind_param->sm_cmd->Code == SM_PAIRING_PUBLIC_KEY_CODE) {
            sm_fsm_data->state_context.authenticating_and_encrypting.sending_code = SM_PAIRING_PUBLIC_KEY_CODE;
            sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
            sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
            sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
            sm_fsm_data->l2cap_notification_node.cb_param = sm_fsm_data;
            l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);
        }
        else if(sm_ind_param->sm_cmd->Code == SM_PAIRING_CONFIRM_CODE) {

        }
    }
}

static void sm_state_authenticating_and_encrypting_ind_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param)
{
    sm_cmd_t *send_pdu = (sm_cmd_t *)l2cap_send_buffer_get(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID);
    uint16_t send_pdu_len = 0;

    if(sm_fsm_data->role == SM_ROLE_RESPONDER) {
        if(sm_fsm_data->state_context.authenticating_and_encrypting.sending_code == SM_PAIRING_PUBLIC_KEY_CODE) {
            send_pdu->Code = SM_PAIRING_PUBLIC_KEY_CODE;
            byte_order_convert(send_pdu->parameters.pairing_public_key.Public_Key_X, sm_context.Public_Key_Inv, sizeof(send_pdu->parameters.pairing_public_key.Public_Key_X));
            byte_order_convert(send_pdu->parameters.pairing_public_key.Public_Key_Y, sm_context.Public_Key_Inv + sizeof(send_pdu->parameters.pairing_public_key.Public_Key_X), sizeof(send_pdu->parameters.pairing_public_key.Public_Key_Y));
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_public_key);
            l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
        }
    }
}

static void sm_fsm_other_handle(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param)
{
    DBG_EPRINTF("unknow state!!!\n");
}

static void sm_channel_handle(uint16_t Connection_Handle, uint16_t Channel_ID, uint8_t *channel_data, uint16_t data_len)
{
    sm_fsm_data_t *sm_fsm_data = NULL;

    sm_fsm_data = sm_fsm_data_find(Connection_Handle, Channel_ID);
    if(sm_fsm_data) {
        // TODO: Determine whether the data is valid
        sm_ind_cmd_received_param_t sm_ind_param = {0};

        sm_ind_param.sm_cmd = (sm_cmd_t *)channel_data;
        fsm_indication(&sm_fsm_data->fsm, SM_IND_CMD_RECEIVED, &sm_ind_param);
    }
}

static void sm_hci_events_handler(uint16_t event_id, void *param)
{
    if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        hci_event_packet_t *event_packet = param;
        sm_fsm_data_t *sm_fsm_data = NULL;

        if(event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
            sm_fsm_data = sm_fsm_data_find(event_packet->Event_Parameter.HCI_Disconnection_Complete.Connection_Handle, L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL);
            if(sm_fsm_data) {
                l2cap_channel_unregister(&sm_fsm_data->channel);
                sm_fsm_data_free(sm_fsm_data);
                DBG_IPRINTF("Connection_Handle=0x%x CID=0x%x\n"
                    , event_packet->Event_Parameter.HCI_Disconnection_Complete.Connection_Handle, L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL);
            }
        }
    }
}

static void sm_gap_events_handler(uint16_t event_id, void *param)
{
    if(event_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        gap_evt_peripheral_connected_param_t *gap_evt_peripheral_connected_param = param;
        sm_fsm_data_t *sm_fsm_data = NULL;

        sm_fsm_data = sm_free_fsm_data_get();
        sm_fsm_data->role = SM_ROLE_RESPONDER;
        sm_fsm_data->Connection_Handle = gap_evt_peripheral_connected_param->Connection_Handle;
        sm_fsm_data->Channel_ID = L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL;
        fsm_init(&sm_fsm_data->fsm, sm_fsm_table, sizeof(sm_fsm_table)/sizeof(sm_fsm_table[0]), SM_STATE_IDLE, (void *)sm_fsm_other_handle, sm_fsm_data);
        sm_fsm_data->Responder_AddrType = gap_evt_peripheral_connected_param->local_device_address_type;
        memcpy(sm_fsm_data->Responder_BD_ADDR, gap_evt_peripheral_connected_param->local_device_address, sizeof(sm_fsm_data->Responder_BD_ADDR));
        sm_fsm_data->Initiator_AddrType = gap_evt_peripheral_connected_param->peer_device_address_type;
        memcpy(sm_fsm_data->Initiator_BD_ADDR, gap_evt_peripheral_connected_param->peer_device_address, sizeof(sm_fsm_data->Initiator_BD_ADDR));
        sm_fsm_data->channel.Connection_Handle = sm_fsm_data->Connection_Handle;
        sm_fsm_data->channel.Local_Channel_ID = L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL;
        sm_fsm_data->channel.Peer_Channel_ID = L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL;
        sm_fsm_data->channel.mode = L2CAP_MODE_BASIC_L2CAP;
        sm_fsm_data->channel.MTU = SM_CHANNEL_MTU;
        sm_fsm_data->channel.MPS = sm_fsm_data->channel.MTU;
        sm_fsm_data->channel.receive_data = sm_fsm_data->channel_receive_buffer;
        sm_fsm_data->channel.send_data = sm_fsm_data->channel_send_buffer;
        sm_fsm_data->channel.handle = sm_channel_handle;
        sm_fsm_data->channel.can_send_notification_list = NULL;
        l2cap_channel_register(&sm_fsm_data->channel);
    }
}

// LE Set Random Address command
// Read BD_ADDR command

void sm_init(sm_init_param_t *param)
{
    const struct uECC_Curve_t * curve = uECC_secp256r1();
    uint8_t i = 0;

    DBG_IPRINTF("sm_init start\r\n");
    byte_order_convert(sm_context.IR_Inv, param->IR, sizeof(sm_context.IR_Inv));
    byte_order_convert(sm_context.ER_Inv, param->IR, sizeof(sm_context.ER_Inv));
    sm_context.IO_Capability = param->IO_Capability;
    sm_context.AuthReq = param->AuthReq;
    sm_context.Maximum_Encryption_Key_Size = param->Maximum_Encryption_Key_Size;
    sm_context.Initiator_Key_Distribution = param->Initiator_Key_Distribution;
    sm_context.Responder_Key_Distribution = param->Responder_Key_Distribution;
    sm_context.hci_events_handler_node.handle = sm_hci_events_handler;
    hci_events_handler_register(&sm_context.hci_events_handler_node);
    sm_context.gap_events_handler_node.handle = sm_gap_events_handler;
    gap_events_handler_register(&sm_context.gap_events_handler_node);
    for(; i < 8; i++) {
        *(uint32_t *)&sm_context.Private_Key_Inv[4*i] = (uint32_t)rand();
    }
    uECC_compute_public_key(sm_context.Private_Key_Inv, sm_context.Public_Key_Inv, curve);
}