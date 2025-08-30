#ifndef _SM_COMMON_H
#define _SM_COMMON_H

#include <stdint.h>
#include <string.h>
#include "l2cap_ui.h"
// #include "sm_req.h"
#include "sm_events.h"
#include "sm_cmd.h"

#define SM_CHANNEL_MTU  (65)  // LE Secure Connections is supported

typedef enum sm_role_e {
    SM_ROLE_NULL,
    SM_ROLE_INITIATOR,
    SM_ROLE_RESPONDER,
} sm_role_t;

typedef enum sm_connection_state_s {
    SM_CONNECTION_STATE_CLOSED,
    SM_CONNECTION_STATE_OPENED,
    SM_CONNECTION_STATE_PAIRING_FEATURE_EXCHANGE,
    SM_CONNECTION_STATE_AUTHENTICATING_AND_ENCRYPTING,
    SM_CONNECTION_STATE_TRANSPORT_SPECIFIC_KEY_DISTRIBUTION,
    SM_CONNECTION_STATE_SECURITY_ESTABLISHED,
    SM_CONNECTION_STATE_SECURITY_RE_ESTABLISHED,
} sm_connection_state_t;

typedef struct sm_connection_state_authenticating_and_encrypting_s {
    uint8_t waiting_send_code;
} sm_connection_state_authenticating_and_encrypting_t;

typedef struct sm_connection_state_transport_specific_key_distribution_s {
    uint8_t waiting_send_code;
} sm_connection_state_transport_specific_key_distribution_t;


typedef union sm_connection_state_context_u {
    sm_connection_state_authenticating_and_encrypting_t authenticating_and_encrypting;
    sm_connection_state_transport_specific_key_distribution_t transport_specific_key_distribution;
} sm_connection_state_context_t;

typedef enum sm_pairing_mode_e {
    SM_PAIRING_MODE_LEGACY, // LE legacy pairing
    SM_PAIRING_MODE_SC,  // LE Secure Connections pairing
} sm_pairing_mode_t;

typedef enum sm_key_generation_method_e {
    SM_KEY_GENERATION_METHOD_JUST_WORKS,
    SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY,
    SM_KEY_GENERATION_METHOD_NUMERIC_COMPARISON,
    SM_KEY_GENERATION_METHOD_OUT_OF_BAND,
} sm_key_generation_method_t;

typedef struct sm_connection_resource_s {
    node_t *next;
    gap_handle_t gap_handle;
    uint16_t Connection_Handle;
    l2cap_channel_node_t channel;
    l2cap_channel_handle_t channel_handle;
    hci_cmd_send_node_t hci_cmd_send_node;

    uint8_t send_buffer[SM_CHANNEL_MTU];
    l2cap_req_node_t l2cap_req_node;
    sm_connection_state_t state;
    sm_connection_state_context_t state_context;
    node_t *req_list;
    uint8_t waiting_send_code;

    sm_role_t role;
    uint8_t IR[16];
    uint8_t ER[16];
    uint8_t initiator_address_type;
    uint8_t initiator_address[6];
    uint8_t responder_address_type;
    uint8_t responder_address[6];
    sm_pairing_request_parameter_t initiator_feature;
    sm_pairing_response_parameter_t responder_feature;
    sm_pairing_mode_t pairing_mode;
    sm_key_generation_method_t key_generation_method;
    uint8_t SM_Local_DIV_Inv[16];
    uint8_t CSRK_Inv[16];
    uint8_t Remote_Public_Key_Inv[64];
    uint8_t Nb_Inv[16];
    uint8_t Cb_Inv[16];
    uint8_t Na_Inv[16];
    uint8_t DHKey_Inv[32];
    uint8_t MacKey_Inv[16];
    uint8_t LTK_Inv[16];
    uint8_t Local_Eb_Inv[16];

    uint8_t Remote_IRK_Inv[16];
    uint8_t remote_identity_address_type;
    uint8_t remote_identity_address[6];
    uint8_t Remote_CSRK_Inv[16];

    uint8_t Local_TK_Inv[16];
    uint8_t Local_LP_RAND_Inv[16];
    uint8_t Remote_LP_CONFIRM[16];
    uint8_t STK_Inv[16];
    uint8_t Remote_LTK_Inv[16];
    uint8_t Remote_EDIV_Inv[2];
    uint8_t Remote_Rand_Inv[8];


} sm_connection_resource_t;

#endif  // _SM_COMMON_H
