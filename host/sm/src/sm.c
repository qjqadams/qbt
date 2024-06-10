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
#include "ecc.h"
#include "ecc_dh.h"
#include "bt_crypto_ui.h"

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

typedef union sm_state_authenticating_and_encrypting_context_e {
    struct {
        sm_cmd_code_t sending_code;
    } for_ind_l2cap_can_send_now;
    struct {
        hci_cmd_code_t sending_code;
    } for_ind_hci_command_can_send_now;
} sm_state_authenticating_and_encrypting_context_t;

typedef union sm_state_transport_specific_key_distribution_context_e {
    struct {
        sm_cmd_code_t sending_code;
    } for_ind_l2cap_can_send_now;
} sm_state_transport_specific_key_distribution_context_t;

typedef union sm_state_context_u {
    // sm_state_pairing_feature_exchange_context_t responder_pairing_feature_exchange;
    sm_state_authenticating_and_encrypting_context_t authenticating_and_encrypting;
    sm_state_transport_specific_key_distribution_context_t transport_specific_key_distribution;
} sm_state_context_t;

typedef enum sm_indication_e {
    SM_IND_CMD_RECEIVED,
    SM_IND_L2CAP_CAN_SEND_NOW,
    SM_IND_LTK_REQUEST,
    SM_IND_HCI_COMMAND_CAN_SEND_NOW,
    SM_IND_ENCRYPTION_CHANGE,
} sm_indication_t;

typedef struct sm_ind_cmd_received_param_s {
    sm_cmd_t *sm_cmd;
} sm_ind_cmd_received_param_t;

typedef struct sm_ind_ltk_request_param_s {
    uint8_t Random_Number_Inv[8];
    uint8_t Encrypted_Diversifier_Inv[2];
} sm_ind_ltk_request_param_t;

typedef struct sm_ind_encryption_change_param_s {
    uint8_t Status;
    uint8_t Encryption_Enabled;
} sm_ind_encryption_change_param_t;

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
    hci_can_send_notification_node_t hci_cmd_notification_node;

    uint8_t Responder_AddrType;
    uint8_t Responder_BD_ADDR[6];
    uint8_t Initiator_AddrType;
    uint8_t Initiator_BD_ADDR[6];

    sm_pairing_request_parameter_t initiator_feature;
    sm_pairing_response_parameter_t responder_feature;
    sm_pairing_mode_t pairing_mode;
    sm_key_generation_method_t key_generation_method;

    uint8_t Initiator_Public_Key_Inv[64];
    uint8_t Nb_Inv[16];
    uint8_t Cb_Inv[16];
    uint8_t Na_Inv[16];

    uint8_t DHKey_Inv[32];
    uint8_t MacKey_Inv[16];
    uint8_t LTK_Inv[16];
    uint8_t Local_Eb_Inv[16];
    uint8_t IRK_Inv;

} sm_fsm_data_t;
sm_fsm_data_t sm_fsm_datas[MAX_NUM_SM_FSM] = {0};

typedef struct sm_context_s {
    hci_events_handler_node_t hci_events_handler_node;
    gap_events_handler_node_t gap_events_handler_node;
    uint8_t IR_Inv[16];
    uint8_t ER_Inv[16];
    uint8_t DIV_Inv[16];
    uint8_t IRK_Inv[16];
    uint8_t CSRK_Inv[16];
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
static void sm_state_idle_ind_ltk_request(sm_fsm_data_t *sm_fsm_data, sm_ind_ltk_request_param_t *sm_ind_param);
static void sm_state_pairing_feature_exchange_ind_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param);
static void sm_state_authenticating_and_encrypting_ind_cmd_received(sm_fsm_data_t *sm_fsm_data, sm_ind_cmd_received_param_t *sm_ind_param);
static void sm_state_authenticating_and_encrypting_ind_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param);
static void sm_state_authenticating_and_encrypting_ind_ltk_request(sm_fsm_data_t *sm_fsm_data, sm_ind_ltk_request_param_t *sm_ind_param);
static void sm_state_authenticating_and_encrypting_ind_hci_command_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param);
static void sm_state_transport_specific_key_distribution_ind_encryption_change(sm_fsm_data_t *sm_fsm_data, sm_ind_encryption_change_param_t *sm_ind_param);
static void sm_state_transport_specific_key_distribution_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param);


fsm_table_t sm_fsm_table[] = {
    {SM_STATE_IDLE, SM_IND_CMD_RECEIVED, (void *)sm_state_idle_ind_cmd_received},
    {SM_STATE_IDLE, SM_IND_LTK_REQUEST, (void *)sm_state_idle_ind_ltk_request},
    {SM_STATE_PAIRING_FEATURE_EXCHANGE, SM_IND_L2CAP_CAN_SEND_NOW, (void *)sm_state_pairing_feature_exchange_ind_l2cap_can_send_now},
    {SM_STATE_AUTHENTICATING_AND_ENCRYPTING, SM_IND_CMD_RECEIVED, (void *)sm_state_authenticating_and_encrypting_ind_cmd_received},
    {SM_STATE_AUTHENTICATING_AND_ENCRYPTING, SM_IND_L2CAP_CAN_SEND_NOW, (void *)sm_state_authenticating_and_encrypting_ind_l2cap_can_send_now},
    {SM_STATE_AUTHENTICATING_AND_ENCRYPTING, SM_IND_LTK_REQUEST, (void *)sm_state_authenticating_and_encrypting_ind_ltk_request},
    {SM_STATE_AUTHENTICATING_AND_ENCRYPTING, SM_IND_HCI_COMMAND_CAN_SEND_NOW, (void *)sm_state_authenticating_and_encrypting_ind_hci_command_can_send_now},
    {SM_STATE_TRANSPORT_SPECIFIC_KEY_DISTRIBUTION, SM_IND_ENCRYPTION_CHANGE, (void *)sm_state_transport_specific_key_distribution_ind_encryption_change},
    {SM_STATE_TRANSPORT_SPECIFIC_KEY_DISTRIBUTION, SM_IND_L2CAP_CAN_SEND_NOW, (void *)sm_state_transport_specific_key_distribution_l2cap_can_send_now},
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
    fsm_indication((fsm_t *)param, SM_IND_L2CAP_CAN_SEND_NOW, NULL);
}

static void sm_hci_can_send_notification_cb(void *param)
{
    fsm_indication((fsm_t *)param, SM_IND_HCI_COMMAND_CAN_SEND_NOW, NULL);
}

static void sm_state_idle_ind_ltk_request(sm_fsm_data_t *sm_fsm_data, sm_ind_ltk_request_param_t *sm_ind_param)
{
    uint8_t zero_arry[8] = {0};

    // reconnect
    if(memcmp(sm_ind_param->Encrypted_Diversifier_Inv, zero_arry, sizeof(sm_ind_param->Encrypted_Diversifier_Inv))
        && memcmp(sm_ind_param->Random_Number_Inv, zero_arry, sizeof(sm_ind_param->Random_Number_Inv))) {
        // SM_PAIRING_MODE_LEGACY

    }
    else {
        // SM_PAIRING_MODE_SC
    }
}

static void sm_state_idle_ind_cmd_received(sm_fsm_data_t *sm_fsm_data, sm_ind_cmd_received_param_t *sm_ind_param)
{
    if((sm_fsm_data->role == SM_ROLE_RESPONDER) && (sm_ind_param->sm_cmd->Code == SM_PAIRING_REQUEST_CODE)) {
        memcpy(&sm_fsm_data->initiator_feature, &sm_ind_param->sm_cmd->parameters.pairing_request, sizeof(sm_fsm_data->initiator_feature));
        sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
        sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
        sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
        sm_fsm_data->l2cap_notification_node.cb_param = &sm_fsm_data->fsm;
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
        if((sm_fsm_data->initiator_feature.AuthReq & SM_AUTHREQ_FLAG_SC_MASK) && (send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_SC_MASK)) {
            // LE Secure Connections pairing
            sm_fsm_data->pairing_mode = SM_PAIRING_MODE_SC;
        }
        else {
            // LE legacy pairing
            sm_fsm_data->pairing_mode = SM_PAIRING_MODE_LEGACY;
        }

        // Determine key generation method
        if(sm_fsm_data->pairing_mode == SM_PAIRING_MODE_SC) {
            if(sm_fsm_data->initiator_feature.OOB_data_flag || send_pdu->parameters.pairing_response.OOB_data_flag) {
                // Use OOB
                DBG_EPRINTF("OOB is not supported.");
                // TODO: send pairing failed
            }
            else if(!(sm_fsm_data->initiator_feature.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK) && !(send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK)) {
                // Use Just Works
                sm_fsm_data->key_generation_method = SM_KEY_GENERATION_METHOD_JUST_WORKS;
            }
            else {
                // Use IO Capabilities
                sm_fsm_data->key_generation_method = secure_connection_key_generation_method_map[send_pdu->parameters.pairing_response.IO_Capability][sm_fsm_data->initiator_feature.IO_Capability];
            }
        }
        else {
            if(sm_fsm_data->initiator_feature.OOB_data_flag && send_pdu->parameters.pairing_response.OOB_data_flag) {
                // Use OOB
                DBG_EPRINTF("OOB is not supported.");
                // TODO: send pairing failed
            }
            else if(!(sm_fsm_data->initiator_feature.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK) && !(send_pdu->parameters.pairing_response.AuthReq & SM_AUTHREQ_FLAG_MITM_MASK)) {
                // Use Just Works
                sm_fsm_data->key_generation_method = SM_KEY_GENERATION_METHOD_JUST_WORKS;
            }
            else {
                // Use IO Capabilities
                sm_fsm_data->key_generation_method = legacy_key_generation_method_map[send_pdu->parameters.pairing_response.IO_Capability][sm_fsm_data->initiator_feature.IO_Capability];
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
            byte_order_convert(sm_fsm_data->Initiator_Public_Key_Inv, sm_ind_param->sm_cmd->parameters.pairing_public_key.Public_Key_X, sizeof(sm_ind_param->sm_cmd->parameters.pairing_public_key.Public_Key_X));
            byte_order_convert(sm_fsm_data->Initiator_Public_Key_Inv + sizeof(sm_ind_param->sm_cmd->parameters.pairing_public_key.Public_Key_X), sm_ind_param->sm_cmd->parameters.pairing_public_key.Public_Key_Y, sizeof(sm_ind_param->sm_cmd->parameters.pairing_public_key.Public_Key_Y));
            sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_l2cap_can_send_now.sending_code = SM_PAIRING_PUBLIC_KEY_CODE;
            sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
            sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
            sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
            sm_fsm_data->l2cap_notification_node.cb_param = &sm_fsm_data->fsm;
            l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);
        }
        else if(sm_ind_param->sm_cmd->Code == SM_PAIRING_RANDOM_CODE) {
            // save Na
            byte_order_convert(sm_fsm_data->Na_Inv, sm_ind_param->sm_cmd->parameters.pairing_random.Random_value, sizeof(sm_fsm_data->Na_Inv));
            sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_l2cap_can_send_now.sending_code = SM_PAIRING_RANDOM_CODE;
            sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
            sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
            sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
            sm_fsm_data->l2cap_notification_node.cb_param = &sm_fsm_data->fsm;
            l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);
        }
        else if(sm_ind_param->sm_cmd->Code == SM_PAIRING_DHKEY_CHECK_CODE) {
            const struct uECC_Curve_t *curve = uECC_secp256r1();
            uint8_t BD_ADDR_C_Inv[7] = {0};
            uint8_t BD_ADDR_P_Inv[7] = {0};
            uint8_t tmp[32] = {0};
            uint8_t r_inv[16] = {0};
            uint8_t iocap_inv[3] = {0};
            uint8_t Local_Ea_Inv[16] = {0};

            bt_crypto_g2(sm_fsm_data->Initiator_Public_Key_Inv, sm_context.Public_Key_Inv, sm_fsm_data->Na_Inv, sm_fsm_data->Nb_Inv, tmp);
            DBG_IPRINTF("Vb: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n", tmp[0], tmp[1], tmp[2], tmp[3], tmp[4], tmp[5]);
            // TODO: report Vb to upper layer
            // Compute the DHKey
            uECC_shared_secret(sm_fsm_data->Initiator_Public_Key_Inv, sm_context.Private_Key_Inv, sm_fsm_data->DHKey_Inv, curve);
            // Compute the LTK and MacKey
            // The least significant bit in the most significant octet in both BD_ADDR_C and BD_ADDR_P is set to 1 if the address 
            // is a random address and set to 0 if the address is a public address. The 7 most significant bits of the most significant 
            // octet in both BD_ADDR_C and BD_ADDR_P are set to 0. (core5.4 P1555)
            BD_ADDR_C_Inv[0] = sm_fsm_data->Initiator_AddrType;
            byte_order_convert(BD_ADDR_C_Inv + 1, sm_fsm_data->Initiator_BD_ADDR, sizeof(sm_fsm_data->Initiator_BD_ADDR));
            BD_ADDR_P_Inv[0] = sm_fsm_data->Responder_AddrType;
            byte_order_convert(BD_ADDR_P_Inv + 1, sm_fsm_data->Responder_BD_ADDR, sizeof(sm_fsm_data->Responder_BD_ADDR));
            // MacKey || LTK = f5(DHKey, Nc, Np, BD_ADDR_C, BD_ADDR_P)
            bt_crypto_f5(sm_fsm_data->DHKey_Inv, sm_fsm_data->Na_Inv, sm_fsm_data->Nb_Inv, BD_ADDR_C_Inv, BD_ADDR_P_Inv, tmp);
            memcpy(sm_fsm_data->MacKey_Inv, tmp, sizeof(sm_fsm_data->MacKey_Inv));
            memcpy(sm_fsm_data->LTK_Inv, tmp + sizeof(sm_fsm_data->MacKey_Inv), sizeof(sm_fsm_data->LTK_Inv));
            //calculate DHKey Check value Ea, Ea = f6(MacKey, Na, Nb, 0, IOcapA, A, B)
            byte_order_convert(iocap_inv, (uint8_t *)&sm_fsm_data->initiator_feature, sizeof(iocap_inv));
            bt_crypto_f6(sm_fsm_data->MacKey_Inv, sm_fsm_data->Na_Inv, sm_fsm_data->Nb_Inv, r_inv, iocap_inv, BD_ADDR_C_Inv, BD_ADDR_P_Inv, Local_Ea_Inv);
            byte_order_convert(tmp, Local_Ea_Inv, sizeof(Local_Ea_Inv));
            // check Ea
            if(!memcmp(tmp, sm_ind_param->sm_cmd->parameters.pairing_dhkey_check.DHKey_Check, sizeof(sm_ind_param->sm_cmd->parameters.pairing_dhkey_check.DHKey_Check))) {
                //calculate DHKey Check value Ea, Ea = f6(MacKey, Na, Nb, rb, IOcapA, A, B)
                byte_order_convert(iocap_inv, (uint8_t *)&sm_fsm_data->responder_feature, sizeof(iocap_inv));
                bt_crypto_f6(sm_fsm_data->MacKey_Inv, sm_fsm_data->Nb_Inv, sm_fsm_data->Na_Inv, r_inv, iocap_inv, BD_ADDR_P_Inv, BD_ADDR_C_Inv, sm_fsm_data->Local_Eb_Inv);
                sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_l2cap_can_send_now.sending_code = SM_PAIRING_DHKEY_CHECK_CODE;
                sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
                sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
                sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
                sm_fsm_data->l2cap_notification_node.cb_param = &sm_fsm_data->fsm;
                l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);
            }
            else {
                DBG_IPRINTF("DHKey checks fialed!!!\n");
                // TODO: send fialed
            }
        }
    }
}

static void sm_state_authenticating_and_encrypting_ind_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param)
{
    sm_cmd_t *send_pdu = (sm_cmd_t *)l2cap_send_buffer_get(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID);
    uint16_t send_pdu_len = 0;
    uint8_t i = 0;

    if(sm_fsm_data->role == SM_ROLE_RESPONDER) {
        if((sm_fsm_data->key_generation_method == SM_KEY_GENERATION_METHOD_JUST_WORKS) || (sm_fsm_data->key_generation_method == SM_KEY_GENERATION_METHOD_NUMERIC_COMPARISON)) {
            if(sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_l2cap_can_send_now.sending_code == SM_PAIRING_PUBLIC_KEY_CODE) {
                send_pdu->Code = SM_PAIRING_PUBLIC_KEY_CODE;
                byte_order_convert(send_pdu->parameters.pairing_public_key.Public_Key_X, sm_context.Public_Key_Inv, sizeof(send_pdu->parameters.pairing_public_key.Public_Key_X));
                byte_order_convert(send_pdu->parameters.pairing_public_key.Public_Key_Y, sm_context.Public_Key_Inv + sizeof(send_pdu->parameters.pairing_public_key.Public_Key_X), sizeof(send_pdu->parameters.pairing_public_key.Public_Key_Y));
                send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_public_key);
                l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
                // 2b. Select Random Nb
                for(i = 0; i < 4; i++) {
                    *(uint32_t *)&sm_fsm_data->Nb_Inv[4*i] = (uint32_t)rand();
                }
                bt_crypto_f4(sm_context.Public_Key_Inv, sm_fsm_data->Initiator_Public_Key_Inv, sm_fsm_data->Nb_Inv, 0, sm_fsm_data->Cb_Inv);
                // wait to send Pairing Confirm (Cb)
                sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_l2cap_can_send_now.sending_code = SM_PAIRING_CONFIRM_CODE;
                sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
                sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
                sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
                sm_fsm_data->l2cap_notification_node.cb_param = &sm_fsm_data->fsm;
                l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);
            }
            else if(sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_l2cap_can_send_now.sending_code == SM_PAIRING_CONFIRM_CODE) {
                send_pdu->Code = SM_PAIRING_CONFIRM_CODE;
                byte_order_convert(send_pdu->parameters.pairing_confirm.Confirm_Value, sm_fsm_data->Cb_Inv, sizeof(sm_fsm_data->Cb_Inv));
                send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_confirm);
                l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
            }
            else if(sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_l2cap_can_send_now.sending_code == SM_PAIRING_RANDOM_CODE) {
                send_pdu->Code = SM_PAIRING_RANDOM_CODE;
                byte_order_convert(send_pdu->parameters.pairing_random.Random_value, sm_fsm_data->Nb_Inv, sizeof(sm_fsm_data->Nb_Inv));
                send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_confirm);
                l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
            }
            else if(sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_l2cap_can_send_now.sending_code == SM_PAIRING_DHKEY_CHECK_CODE) {
                send_pdu->Code = SM_PAIRING_DHKEY_CHECK_CODE;
                byte_order_convert(send_pdu->parameters.pairing_dhkey_check.DHKey_Check, sm_fsm_data->Local_Eb_Inv, sizeof(sm_fsm_data->Local_Eb_Inv));
                send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.pairing_dhkey_check);
                l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
            }
        }
    }
}

static void sm_state_authenticating_and_encrypting_ind_ltk_request(sm_fsm_data_t *sm_fsm_data, sm_ind_ltk_request_param_t *sm_ind_param)
{
    uint8_t zero_arry[8] = {0};

    if(!memcmp(sm_ind_param->Encrypted_Diversifier_Inv, zero_arry, sizeof(sm_ind_param->Encrypted_Diversifier_Inv))
        && !memcmp(sm_ind_param->Random_Number_Inv, zero_arry, sizeof(sm_ind_param->Random_Number_Inv))) {
        if(sm_fsm_data->pairing_mode == SM_PAIRING_MODE_SC) {
            sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_hci_command_can_send_now.sending_code = HCI_LE_LONG_TERM_KEY_REQUEST_REPLY;
            sm_fsm_data->hci_cmd_notification_node.cb = sm_hci_can_send_notification_cb;
            sm_fsm_data->hci_cmd_notification_node.param = &sm_fsm_data->fsm;
            hci_cmd_can_send_notification_add(&sm_fsm_data->hci_cmd_notification_node);
        }
        else {  // SM_PAIRING_MODE_LEGACY

        }
    }
}

static void sm_state_authenticating_and_encrypting_ind_hci_command_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param)
{
    if(sm_fsm_data->state_context.authenticating_and_encrypting.for_ind_hci_command_can_send_now.sending_code == HCI_LE_LONG_TERM_KEY_REQUEST_REPLY) {
        hci_cmd_packet_t *cmd_packet = NULL;

        cmd_packet = hci_cmd_send_buffer_get();
        cmd_packet->header.OpCode = HCI_LE_LONG_TERM_KEY_REQUEST_REPLY;
        cmd_packet->header.Parameter_Total_Length = sizeof(HCI_LE_Long_Term_Key_Request_Reply_t);
        cmd_packet->Parameter.HCI_LE_Long_Term_Key_Request_Reply.Connection_Handle = sm_fsm_data->Connection_Handle;
        byte_order_convert(cmd_packet->Parameter.HCI_LE_Long_Term_Key_Request_Reply.Long_Term_Key, sm_fsm_data->LTK_Inv, sizeof(sm_fsm_data->LTK_Inv));
        hci_cmd_packet_send(cmd_packet);
        fsm_state_change(&sm_fsm_data->fsm, SM_STATE_TRANSPORT_SPECIFIC_KEY_DISTRIBUTION);
    }
}

static void sm_state_transport_specific_key_distribution_ind_encryption_change(sm_fsm_data_t *sm_fsm_data, sm_ind_encryption_change_param_t *sm_ind_param)
{
    if(!sm_ind_param->Status && (sm_ind_param->Encryption_Enabled == 0x01)) {
        if(sm_fsm_data->role == SM_ROLE_RESPONDER) {
            if(sm_fsm_data->pairing_mode == SM_PAIRING_MODE_SC) {
                if(SM_KEY_DISTRIBUTION_FLAG_IDKEY & sm_fsm_data->initiator_feature.Responder_Key_Distribution & sm_fsm_data->responder_feature.Responder_Key_Distribution) {
                    sm_fsm_data->state_context.transport_specific_key_distribution.for_ind_l2cap_can_send_now.sending_code = SM_IDENTITY_INFORMATION_CODE;
                    sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
                    sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
                    sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
                    sm_fsm_data->l2cap_notification_node.cb_param = &sm_fsm_data->fsm;
                    l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);                    
                }
            }
            else {
                // SM_PAIRING_MODE_LEGACY
            }
        }
    }
}

static void sm_state_transport_specific_key_distribution_l2cap_can_send_now(sm_fsm_data_t *sm_fsm_data, void *sm_ind_param)
{
    sm_cmd_t *send_pdu = (sm_cmd_t *)l2cap_send_buffer_get(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID);
    uint16_t send_pdu_len = 0;

    if(sm_fsm_data->role == SM_ROLE_RESPONDER) {
        if(sm_fsm_data->state_context.transport_specific_key_distribution.for_ind_l2cap_can_send_now.sending_code == SM_IDENTITY_INFORMATION_CODE) {
            send_pdu->Code = SM_IDENTITY_INFORMATION_CODE;
            byte_order_convert(send_pdu->parameters.identity_information.Identity_Resolving_Key, sm_context.IRK_Inv, sizeof(sm_context.IRK_Inv));
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.identity_information);
            l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
            sm_fsm_data->state_context.transport_specific_key_distribution.for_ind_l2cap_can_send_now.sending_code = SM_IDENTITY_ADDRESS_INFORMATION_CODE;
            sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
            sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
            sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
            sm_fsm_data->l2cap_notification_node.cb_param = &sm_fsm_data->fsm;
            l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);  
        }
        else if(sm_fsm_data->state_context.transport_specific_key_distribution.for_ind_l2cap_can_send_now.sending_code == SM_IDENTITY_ADDRESS_INFORMATION_CODE) {
            send_pdu->Code = SM_IDENTITY_ADDRESS_INFORMATION_CODE;
            send_pdu->parameters.identity_address_information.AddrType = sm_context.Local_AddrType;
            memcpy(send_pdu->parameters.identity_address_information.BD_ADDR, sm_context.Local_BD_ADDR, sizeof(sm_context.Local_BD_ADDR));
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.identity_address_information);
            l2cap_packet_send(sm_fsm_data->Connection_Handle, sm_fsm_data->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
            sm_fsm_data->state_context.transport_specific_key_distribution.for_ind_l2cap_can_send_now.sending_code = SM_SIGNING_INFORMATION_CODE;
            sm_fsm_data->l2cap_notification_node.Connection_Handle = sm_fsm_data->Connection_Handle;
            sm_fsm_data->l2cap_notification_node.Local_Channel_ID = sm_fsm_data->Channel_ID;
            sm_fsm_data->l2cap_notification_node.cb = sm_l2cap_can_send_notification_cb;
            sm_fsm_data->l2cap_notification_node.cb_param = &sm_fsm_data->fsm;
            l2cap_can_send_notification_add(&sm_fsm_data->l2cap_notification_node);  
        }
        else if(sm_fsm_data->state_context.transport_specific_key_distribution.for_ind_l2cap_can_send_now.sending_code == SM_SIGNING_INFORMATION_CODE) {
            send_pdu->Code = SM_SIGNING_INFORMATION_CODE;
            memcpy(send_pdu->parameters.signing_information.Signature_Key, sm_context.CSRK_Inv, sizeof(sm_context.CSRK_Inv));
            send_pdu_len = sizeof(send_pdu->Code) + sizeof(send_pdu->parameters.signing_information);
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

static void sm_hci_events_handler(uint16_t event_id, void *param, void *original_param)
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
        else if(event_packet->header.Event_Code == HCI_ENCRYPTION_CHANGE_V1_CODE) {
            sm_fsm_data = sm_fsm_data_find(event_packet->Event_Parameter.HCI_Encryption_Change_v1.Connection_Handle, L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL);
            if(sm_fsm_data) {
                sm_ind_encryption_change_param_t sm_ind_param = {0};

                sm_ind_param.Encryption_Enabled = event_packet->Event_Parameter.HCI_Encryption_Change_v1.Encryption_Enabled;
                sm_ind_param.Status = event_packet->Event_Parameter.HCI_Encryption_Change_v1.Status;
                fsm_indication(&sm_fsm_datas->fsm, SM_IND_ENCRYPTION_CHANGE, &sm_ind_param);
            }
        }
        else if(event_packet->header.Event_Code == HCI_META_EVENT_CODE) {
            if(event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_LONG_TERM_KEY_REQUEST_SUBEVENT_CODE) {
                sm_fsm_data = sm_fsm_data_find(event_packet->Event_Parameter.HCI_LE_Long_Term_Key_Request.Connection_Handle, L2CAP_CID_LE_SECURITY_MANAGER_PROTOCOL);
                if(sm_fsm_data) {
                    sm_ind_ltk_request_param_t sm_ind_param = {0};

                    byte_order_convert(sm_ind_param.Encrypted_Diversifier_Inv, event_packet->Event_Parameter.HCI_LE_Long_Term_Key_Request.Encrypted_Diversifier, sizeof(sm_ind_param.Encrypted_Diversifier_Inv));
                    byte_order_convert(sm_ind_param.Random_Number_Inv, event_packet->Event_Parameter.HCI_LE_Long_Term_Key_Request.Random_Number, sizeof(sm_ind_param.Random_Number_Inv));
                    fsm_indication(&sm_fsm_datas->fsm, SM_IND_LTK_REQUEST, &sm_ind_param);
                }
            }
        }
    }
}

static void sm_gap_events_handler(uint16_t event_id, void *param, void *original_param)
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
    const struct uECC_Curve_t *curve = uECC_secp256r1();
    uint8_t i = 0;
    uint8_t d_inv[2] = {0};
    uint8_t r_inv[2] = {0};

    DBG_IPRINTF("sm_init start\r\n");
    byte_order_convert(sm_context.IR_Inv, param->IR, sizeof(sm_context.IR_Inv));
    byte_order_convert(sm_context.ER_Inv, param->IR, sizeof(sm_context.ER_Inv));
    // IRK = d1(IR, 1, 0)
    d_inv[0] = 0x0;
    d_inv[1] = 0x1;
    r_inv[0] = 0x0;
    r_inv[1] = 0x0;
    bt_crypto_d1(sm_context.IR_Inv, d_inv, r_inv, sm_context.IRK_Inv);
    for(; i < 4; i++) {
        *(uint32_t *)&sm_context.DIV_Inv[4*i] = (uint32_t)rand();
    }
    // CSRK = d1(ER, DIV, 1)
    r_inv[0] = 0x0;
    r_inv[1] = 0x1;
    bt_crypto_d1(sm_context.ER_Inv, sm_context.DIV_Inv, r_inv, sm_context.CSRK_Inv);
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