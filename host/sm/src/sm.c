#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "l2cap_ui.h"
#include "hci_ui.h"
#include "sm_pdu.h"
#include "sm_common.h"
#include "byte_order_ui.h"

#define MAX_NUM_SM_FSM  (4)

typedef enum sm_role_e {
    SM_ROLE_NULL,
    SM_ROLE_INITIATOR,
    SM_ROLE_RESPONDER,
} sm_role_t;

typedef enum sm_state_e {
    SM_STATE_IDLE,
    SM_STATE_PHASE_1,
    SM_STATE_PHASE_2,
    SM_STATE_PHASE_3,
} sm_state_t;

typedef enum sm_ind_e {
    SM_PDU_RECEIVED_IND,
    SM_L2CAP_CAN_SEND_NOW_IND,  // no param
} sm_indication_t;

typedef struct sm_pdu_received_indication_param_s {
    uint16_t pdu_len;
    sm_pdu_t *sm_pdu;
} sm_pdu_received_indication_param_t;

typedef union sm_indication_param_u {
    sm_pdu_received_indication_param_t pdu_received;
} sm_indication_param_t;

typedef enum sm_pairing_mode_e {
    SM_PAIRING_MODE_LEGACY, // LE legacy pairing
    SM_PAIRING_MODE_SC,  // LE Secure Connections pairing
} sm_pairing_mode_t;

typedef struct sm_fsm_data_s {
    // TODO: uint8_t Logical_Link_type; // LE-U or ACL-U
    sm_role_t role;
    uint16_t Connection_Handle;
    uint16_t Channel_ID;
    l2cap_channel_node_t channel;
    l2cap_can_send_notification_node_t l2cap_notification_node;
    sm_pdu_t *received_pdu;
    uint16_t received_pdu_len;
    sm_state_t state;
    sm_indication_t indication;
    sm_indication_param_t *indication_param;
    uint8_t Responder_BD_ADDR[6];
    uint8_t Responder_AddrType;
    uint8_t Initiator_BD_ADDR[6];
    uint8_t Initiator_AddrType;

    sm_pairing_request_parameter_t Initiator_feature;
    sm_pairing_response_parameter_t responder_feature;
    sm_pairing_mode_t pairing_mode;
    sm_key_generation_method_t key_generation_method;
} sm_fsm_data_t;
sm_fsm_data_t sm_fsm_datas[MAX_NUM_SM_FSM] = {0};

typedef struct sm_context_s {
    hci_events_handler_node_t hci_events_handler_node;
    uint8_t IR_Inv[16];
    uint8_t ER_Inv[16];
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


static void sm_responder_fsm(sm_fsm_data_t *sm_fsm_data);

static sm_fsm_data_t *sm_free_fsm_data_get(void)
{
    uint8_t i = 0;

    for(;i < MAX_NUM_SM_FSM; i++) {
        if(sm_fsm_datas[i].role == SM_ROLE_NULL) {
            return &sm_fsm_datas[i];
        }
    }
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

static uint8_t sm_can_send_now(void *param)
{
    return true;
}

static void sm_l2cap_can_send_notification_cb(void *param)
{
    sm_fsm_data_t *sm_fsm_data = (sm_fsm_data_t *)param;

    sm_fsm_data->indication = SM_L2CAP_CAN_SEND_NOW_IND;
    sm_fsm_data->indication_param = NULL;
    if(sm_fsm_data->role == SM_ROLE_RESPONDER) {
        sm_responder_fsm(sm_fsm_data);
    }
}

static void sm_responder_fsm(sm_fsm_data_t *sm_fsm_data)
{
    DBG_IPRINTF("sm_responder_fsm: state=0x%x indication=0x%x\n", sm_fsm_data->state, sm_fsm_data->indication);

    if((sm_fsm_data->state == SM_STATE_IDLE) && (sm_fsm_data->indication == SM_PDU_RECEIVED_IND) 
        && (sm_fsm_data->indication_param->pdu_received.sm_pdu->Code == SM_PAIRING_REQUEST_CODE)) {
        sm_pdu_received_indication_param_t *indication_param = (sm_pdu_received_indication_param_t *)sm_fsm_data->indication_param;

        sm_fsm_data->state = SM_STATE_PHASE_1;
        sm_fsm_data->received_pdu = indication_param->sm_pdu;
        sm_fsm_data->received_pdu_len = indication_param->pdu_len;
        sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
        sm_fsm_data->l2cap_notification_node.cb_param = sm_fsm_data;
        sm_fsm_data->l2cap_notification_node.can_send = sm_can_send_now;
        sm_fsm_data->l2cap_notification_node.can_send_param = sm_fsm_data;
        l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);
    }
    else if((sm_fsm_data->state == SM_STATE_PHASE_1) && (sm_fsm_data->indication == SM_L2CAP_CAN_SEND_NOW_IND)
        && (sm_fsm_data->received_pdu->Code == SM_PAIRING_REQUEST_CODE)) {
        sm_pdu_t *received_pdu = sm_fsm_data->received_pdu;
        sm_pdu_t *send_pdu = (sm_pdu_t *)l2cap_send_buffer_get();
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
        if((received_pdu->parameters.pairing_request.AuthReq & SM_AUTHREQ_FLAG_SC_MASK) && (send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_SC_MASK)) {
            // LE Secure Connections pairing
            sm_fsm_data->pairing_mode = SM_PAIRING_MODE_SC;
        }
        else {
            // LE legacy pairing
            sm_fsm_data->pairing_mode = SM_PAIRING_MODE_LEGACY;
        }

        // Determine key generation method
        if(sm_fsm_data->pairing_mode == SM_PAIRING_MODE_SC) {
            if(received_pdu->parameters.pairing_request.OOB_data_flag || send_pdu->parameters.pairing_response.OOB_data_flag) {
                // Use OOB
                DBG_EPRINTF("OOB is not supported.");
                // TODO: send pairing failed
            }
            else if(!(received_pdu->parameters.pairing_request.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK) && !(send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK)) {
                // Use Just Works
                sm_fsm_data->key_generation_method = SM_KEY_GENERATION_METHOD_JUST_WORKS;
            }
            else {
                // Use IO Capabilities
                sm_fsm_data->key_generation_method = secure_connection_key_generation_method_map[send_pdu->parameters.pairing_response.IO_Capability][received_pdu->parameters.pairing_request.IO_Capability];
            }
        }
        else {
            if(received_pdu->parameters.pairing_request.OOB_data_flag && send_pdu->parameters.pairing_response.OOB_data_flag) {
                // Use OOB
                DBG_EPRINTF("OOB is not supported.");
                // TODO: send pairing failed
            }
            else if(!(received_pdu->parameters.pairing_request.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK) && !(send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK)) {
                // Use Just Works
                sm_fsm_data->key_generation_method = SM_KEY_GENERATION_METHOD_JUST_WORKS;
            }
            else {
                // Use IO Capabilities
                sm_fsm_data->key_generation_method = legacy_key_generation_method_map[send_pdu->parameters.pairing_response.IO_Capability][received_pdu->parameters.pairing_request.IO_Capability];
            }
        }

        // save feature of responder and initiator
        memcpy(&sm_fsm_data->Initiator_feature, &received_pdu->parameters.pairing_request, sizeof(sm_fsm_data->Initiator_feature));
        memcpy(&sm_fsm_data->responder_feature, &send_pdu->parameters.pairing_response, sizeof(sm_fsm_data->responder_feature));
        l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
    }
}

// static void sm_initiator_fsm(sm_fsm_data_t *sm_fsm_data, sm_indication_t indication, void *indication_param)
// {

// }

static void sm_channel_handle(uint16_t Connection_Handle, uint16_t Channel_ID, uint8_t *channel_data, uint16_t data_len)
{
    sm_fsm_data_t *sm_fsm_data = NULL;

    sm_fsm_data = sm_fsm_data_find(Connection_Handle, Channel_ID);
    if(sm_fsm_data) {
        sm_pdu_t *sm_pdu = (sm_pdu_t *)channel_data;

        // TODO: check data_len
        if(sm_fsm_data->role == SM_ROLE_RESPONDER) {
            sm_pdu_received_indication_param_t pdu_received_indication_param = {0};

            pdu_received_indication_param.pdu_len = data_len;
            pdu_received_indication_param.sm_pdu = sm_pdu;
            sm_fsm_data->indication = SM_PDU_RECEIVED_IND;
            sm_fsm_data->indication_param = (sm_indication_param_t *)&pdu_received_indication_param;
            sm_responder_fsm(sm_fsm_data);
        }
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
                sm_fsm_data_free(sm_fsm_data);
                DBG_IPRINTF("Connection_Handle=0x%x CID=0x%x\n"
                    , event_packet->Event_Parameter.HCI_Disconnection_Complete.Connection_Handle, L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL);
            }
        }
        else if((event_packet->header.Event_Code == HCI_META_EVENT_CODE) 
            && (event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE)) {
            sm_fsm_data = sm_free_fsm_data_get();
            if(!sm_fsm_data) {
                // TODO: disconnect
                DBG_EPRINTF("sm_free_fsm_data_get fialed!!!\n");
            }
            else {
                if(event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Role == CONNECTION_IS_CENTRAL) {
                    sm_fsm_data->role = SM_ROLE_INITIATOR;
                }
                else if(event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Role == CONNECTION_IS_PERIPHERAL) {
                    sm_fsm_data->role = SM_ROLE_RESPONDER;
                }
                else {
                    DBG_EPRINTF("unkown role=0x%x!!!\n", sm_fsm_data->role);
                }
                sm_fsm_data->Connection_Handle = event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Connection_Handle;
                sm_fsm_data->Channel_ID = L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL;
                sm_fsm_data->state = SM_STATE_IDLE;
                // TODO: Resolvable_Private_Address
                memcpy(sm_fsm_data->Responder_BD_ADDR, sm_context.Local_BD_ADDR, sizeof(sm_fsm_data->Responder_BD_ADDR));
                sm_fsm_data->Responder_AddrType = sm_context.Local_AddrType;
                memcpy(sm_fsm_data->Initiator_BD_ADDR, event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Peer_Address, sizeof(sm_fsm_data->Responder_BD_ADDR));
                sm_fsm_data->Initiator_AddrType = event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Peer_Address_Type;
                sm_fsm_data->channel.Connection_Handle = sm_fsm_data->Connection_Handle;
                sm_fsm_data->channel.Channel_ID = sm_fsm_data->Channel_ID;
                sm_fsm_data->channel.handle = sm_channel_handle;
                l2cap_channel_register(&sm_fsm_data->channel);
            }
        }
    }
}

// LE Set Random Address command
// Read BD_ADDR command

void sm_init(sm_init_param_t *param)
{
    DBG_IPRINTF("sm_init start\r\n");
    byte_order_convert(sm_context.IR_Inv, param->IR, sizeof(sm_context.IR_Inv));
    byte_order_convert(sm_context.ER_Inv, param->IR, sizeof(sm_context.ER_Inv));
    sm_context.IO_Capability = param->IO_Capability;
    sm_context.AuthReq = param->AuthReq;
    sm_context.Maximum_Encryption_Key_Size = param->Maximum_Encryption_Key_Size;
    sm_context.Initiator_Key_Distribution = param->Initiator_Key_Distribution;
    sm_context.Responder_Key_Distribution = param->Responder_Key_Distribution;
    // TODO: check whether the BD_ADDR is correct.
    memcpy(sm_context.Local_BD_ADDR, param->Local_BD_ADDR, sizeof(sm_context.Local_BD_ADDR));
    sm_context.Local_AddrType = param->Local_AddrType;
    sm_context.hci_events_handler_node.handle = sm_hci_events_handler;
    hci_events_handler_register(&sm_context.hci_events_handler_node);
}