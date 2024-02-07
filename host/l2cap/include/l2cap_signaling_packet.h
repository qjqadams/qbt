#ifndef _L2CAP_SIGNALING_PACKET_H
#define _L2CAP_SIGNALING_PACKET_H

typedef enum l2cap_signaling_code_s {
    L2CAP_COMMAND_REJECT_RSP_CODE = 0x01,
    L2CAP_CONNECTION_REQ_CODE = 0x02,
    L2CAP_CONNECTION_RSP_CODE = 0x03,
    L2CAP_CONFIGURATION_REQ_CODE = 0x04,
    L2CAP_CONFIGURATION_RSP_CODE = 0x05,
    L2CAP_DISCONNECTION_REQ_CODE = 0x06,
    L2CAP_DISCONNECTION_RSP_CODE = 0x07,
    L2CAP_ECHO_REQ_CODE = 0x08,
    L2CAP_ECHO_RSP_CODE = 0x09,
    L2CAP_INFORMATION_REQ_CODE = 0x0A,
    L2CAP_INFORMATION_RSP_CODE = 0x0B,
    L2CAP_CONNECTION_PARAMETER_UPDATE_REQ_CODE = 0x12,
    L2CAP_CONNECTION_PARAMETER_UPDATE_RSP_CODE = 0x13,
    L2CAP_LE_CREDIT_BASED_CONNECTION_REQ_CODE = 0x14,
    L2CAP_LE_CREDIT_BASED_CONNECTION_RSP_CODE = 0x15,
    L2CAP_FLOW_CONTROL_CREDIT_IND_CODE = 0x16,
    L2CAP_CREDIT_BASED_CONNECTION_REQ_CODE = 0x17,
    L2CAP_CREDIT_BASED_CONNECTION_RSP_CODE = 0x18,
    L2CAP_CREDIT_BASED_RECONFIGURE_REQ_CODE = 0x19,
    L2CAP_CREDIT_BASED_RECONFIGURE_RSP_CODE = 0x1A,
} l2cap_signaling_code_t;

typedef struct l2cap_signaling_header_s {
    uint8_t Code;
    uint8_t Identifier;
    uint16_t Data_Length;
} l2cap_signaling_header_t;

// L2CAP_COMMAND_REJECT_RSP_CODE = 0x01
typedef struct l2cap_command_reject_rsp_parameter_s {
    uint16_t Reason;
    uint8_t Reason_Data[1];
} __attribute__((packed)) l2cap_command_reject_rsp_parameter_t;

// L2CAP_CONNECTION_REQ_CODE = 0x02
// L2CAP_CONNECTION_RSP_CODE = 0x03
// L2CAP_CONFIGURATION_REQ_CODE = 0x04
// L2CAP_CONFIGURATION_RSP_CODE = 0x05

// L2CAP_DISCONNECTION_REQ_CODE = 0x06
typedef struct l2cap_disconnection_req_parameter_s {
    uint16_t Destination_CID;
    uint16_t Source_CID;
} __attribute__((packed)) l2cap_disconnection_req_parameter_t;

// L2CAP_DISCONNECTION_RSP_CODE = 0x07
typedef struct l2cap_disconnection_rsp_parameter_s {
    uint16_t Destination_CID;
    uint16_t Source_CID;
} __attribute__((packed)) l2cap_disconnection_rsp_parameter_t;

// L2CAP_ECHO_REQ_CODE = 0x08
// L2CAP_ECHO_RSP_CODE = 0x09
// L2CAP_INFORMATION_REQ_CODE = 0x0A
// L2CAP_INFORMATION_RSP_CODE = 0x0B
// L2CAP_CONNECTION_PARAMETER_UPDATE_REQ_CODE = 0x12
// L2CAP_CONNECTION_PARAMETER_UPDATE_RSP_CODE = 0x13
// L2CAP_LE_CREDIT_BASED_CONNECTION_REQ_CODE = 0x14
// L2CAP_LE_CREDIT_BASED_CONNECTION_RSP_CODE = 0x15

// L2CAP_FLOW_CONTROL_CREDIT_IND_CODE = 0x16
typedef struct l2cap_flow_control_credit_ind_parameter_s {
    uint16_t CID;
    uint16_t Credits;
} __attribute__((packed)) l2cap_flow_control_credit_ind_parameter_t;

// L2CAP_CREDIT_BASED_CONNECTION_REQ_CODE = 0x17
typedef struct l2cap_credit_based_connection_req_parameter_s {
    uint16_t SPSM;
    uint16_t MTU;
    uint16_t MPS;
    uint16_t Initial_Credits;
    uint16_t Source_CID[1];
} __attribute__((packed)) l2cap_credit_based_connection_req_parameter_t;

// L2CAP_CREDIT_BASED_CONNECTION_RSP_CODE = 0x18
typedef struct l2cap_credit_based_connection_rsp_parameter_s {
    uint16_t MTU;
    uint16_t MPS;
    uint16_t Initial_Credits;
    uint16_t Result;
    uint16_t Destination_CID[1];
} __attribute__((packed)) l2cap_credit_based_connection_rsp_parameter_t;

// L2CAP_CREDIT_BASED_RECONFIGURE_REQ_CODE = 0x19
typedef struct l2cap_credit_based_reconfigure_req_parameter_s {
    uint16_t MTU;
    uint16_t MPS;
    uint16_t Destination_CID[1];
} __attribute__((packed)) l2cap_credit_based_reconfigure_req_parameter_t;

// L2CAP_CREDIT_BASED_RECONFIGURE_RSP_CODE = 0x1A
typedef struct l2cap_credit_based_reconfigure_rsp_parameter_s {
    uint16_t Result;
} __attribute__((packed)) l2cap_credit_based_reconfigure_rsp_parameter_t;

typedef union l2cap_signaling_parameter_s {
    l2cap_flow_control_credit_ind_parameter_t flow_control_credit_ind;
    l2cap_credit_based_connection_req_parameter_t credit_based_connection_req;
    l2cap_credit_based_connection_rsp_parameter_t credit_based_connection_rsp;
    l2cap_credit_based_reconfigure_req_parameter_t credit_based_reconfigure_req;
    l2cap_credit_based_reconfigure_rsp_parameter_t credit_based_reconfigure_rsp;
} l2cap_signaling_parameter_t;

typedef struct l2cap_signaling_packet_s {
    l2cap_signaling_header_t header;
    l2cap_signaling_parameter_t parameter;
} __attribute__((packed)) l2cap_signaling_packet_t;

#endif  // _L2CAP_SIGNALING_PACKET_H