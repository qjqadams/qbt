#ifndef _ATT_PDU_H
#define _ATT_PDU_H

#include "uuid_ui.h"

#define ATT_ERR_CODE_INVALID_HANDLE  (0x01)
#define ATT_ERR_CODE_READ_NOT_PERMITTED  (0x02)
#define ATT_ERR_CODE_WRITE_NOT_PERMITTED  (0x03)
#define ATT_ERR_CODE_INVALID_PDU  (0x04)
#define ATT_ERR_CODE_INSUFFICIENT_AUTHENTICATION  (0x05)
#define ATT_ERR_CODE_REQUEST_NOT_SUPPORTED  (0x06)
#define ATT_ERR_CODE_INVALID_OFFSET  (0x07)
#define ATT_ERR_CODE_INSUFFICIENT_AUTHORIZATION  (0x08)
#define ATT_ERR_CODE_PREPARE_QUEUE_FULL  (0x09)
#define ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND  (0x0A)
#define ATT_ERR_CODE_ATTRIBUTE_NOT_LONG  (0x0B)
#define ATT_ERR_CODE_ENCRYPTION_KEY_SIZE_TOO_SHORT1  (0x0C)
#define ATT_ERR_CODE_INVALID_ATTRIBUTE_VALUE_LENGTH  (0x0D)
#define ATT_ERR_CODE_UNLIKELY_ERROR  (0x0E)
#define ATT_ERR_CODE_INSUFFICIENT_ENCRYPTION  (0x0F)
#define ATT_ERR_CODE_UNSUPPORTED_GROUP_TYPE  (0x10)
#define ATT_ERR_CODE_INSUFFICIENT_RESOURCES  (0x11)
#define ATT_ERR_CODE_DATABASE_OUT_OF_SYNC  (0x12)
#define ATT_ERR_CODE_VALUE_NOT_ALLOWED  (0x13)
// Application_Error  0x80_-_0x9F
// Common_Profile_and_Service_Error_Codes 0xE0 –0xFF
// Reserved_for_future_use  All other values

#define ATT_ERROR_RSP_OPCODE  (0x01)
#define ATT_EXCHANGE_MTU_REQ_OPCODE  (0x02)
#define ATT_EXCHANGE_MTU_RSP_OPCODE  (0x03)
#define ATT_FIND_INFORMATION_REQ_OPCODE  (0x04)
#define ATT_FIND_INFORMATION_RSP_OPCODE  (0x05)
#define ATT_FIND_BY_TYPE_VALUE_REQ_OPCODE  (0x06)
#define ATT_FIND_BY_TYPE_VALUE_RSP_OPCODE  (0x07)
#define ATT_READ_BY_TYPE_REQ_OPCODE  (0x08)
#define ATT_READ_BY_TYPE_RSP_OPCODE  (0x09)
#define ATT_READ_REQ_OPCODE  (0x0A)
#define ATT_READ_RSP_OPCODE  (0x0B)
#define ATT_READ_BLOB_REQ_OPCODE  (0x0C)
#define ATT_READ_BLOB_RSP_OPCODE  (0x0D)
#define ATT_READ_MULTIPLE_REQ_OPCODE  (0x0E)
#define ATT_READ_MULTIPLE_RSP_OPCODE  (0x0F)
#define ATT_READ_BY_GROUP_TYPE_REQ_OPCODE  (0x10)
#define ATT_READ_BY_GROUP_TYPE_RSP_OPCODE  (0x11)
#define ATT_WRITE_REQ_OPCODE  (0x12)
#define ATT_WRITE_RSP_OPCODE  (0x13)
#define ATT_WRITE_CMD_OPCODE  (0x52)
#define ATT_PREPARE_WRITE_REQ_OPCODE  (0x16)
#define ATT_PREPARE_WRITE_RSP_OPCODE  (0x17)
#define ATT_EXECUTE_WRITE_REQ_OPCODE  (0x18)
#define ATT_EXECUTE_WRITE_RSP_OPCODE  (0x19)
#define ATT_READ_MULTIPLE_VARIABLE_REQ_OPCODE  (0x20)
#define ATT_READ_MULTIPLE_VARIABLE_RSP_OPCODE  (0x21)
#define ATT_MULTIPLE_HANDLE_VALUE_NTF_OPCODE  (0x23)
#define ATT_HANDLE_VALUE_NTF_OPCODE  (0x1B)
#define ATT_HANDLE_VALUE_IND_OPCODE  (0x1D)
#define ATT_HANDLE_VALUE_CFM_OPCODE  (0x1E)
#define ATT_SIGNED_WRITE_CMD_OPCODE  (0xD2)

// ATT_ERROR_RSP_OPCODE  (0x01)
typedef struct att_error_rsp_parameter_s {
    uint8_t Request_Opcode_In_Error;
    uint16_t Attribute_Handle_In_Error;
    uint8_t Error_Code;
} __attribute__((packed)) att_error_rsp_parameter_t;

// ATT_EXCHANGE_MTU_REQ_OPCODE  (0x02)
typedef struct att_exchange_mtu_req_parameter_s {
    uint16_t Client_Rx_MTU;
} __attribute__((packed)) att_exchange_mtu_req_parameter_t;

// ATT_EXCHANGE_MTU_RSP_OPCODE  (0x03)
typedef struct att_exchange_mtu_rsp_parameter_s {
    uint16_t Server_Rx_MTU;
} __attribute__((packed)) att_exchange_mtu_rsp_parameter_t;

// ATT_FIND_INFORMATION_REQ_OPCODE  (0x04)
typedef struct att_find_information_req_parameter_s {
    uint16_t Starting_Handle;
    uint16_t Ending_Handle;
} __attribute__((packed)) att_find_information_req_parameter_t;

// ATT_FIND_INFORMATION_RSP_OPCODE  (0x05)
typedef struct handle_and_16bit_bluetooth_uuid_s {
    uint16_t Handle;
    uuid16_t uuid16;
} __attribute__((packed)) handle_and_16bit_bluetooth_uuid_t;

typedef struct handle_and_128bit_bluetooth_uuid_s {
    uint16_t Handle;
    uuid128_t uuid128;
} __attribute__((packed)) handle_and_128bit_bluetooth_uuid_t;

typedef union att_find_information_rsp_parameter_tuple_s {
    handle_and_16bit_bluetooth_uuid_t Format1;
    handle_and_128bit_bluetooth_uuid_t Format2;
} __attribute__((packed)) att_find_information_rsp_parameter_tuple_t;

typedef struct att_find_information_rsp_parameter_s {
    uint8_t Format;
    att_find_information_rsp_parameter_tuple_t tuple[1];
} __attribute__((packed)) att_find_information_rsp_parameter_t;

// ATT_FIND_BY_TYPE_VALUE_REQ_OPCODE  (0x06)
typedef struct att_find_by_type_value_req_parameter_s {
    uint16_t Starting_Handle;
    uint16_t Ending_Handle;
    uint16_t Attribute_Type;
    uint8_t Attribute_Value[1];
} __attribute__((packed)) att_find_by_type_value_req_parameter_t;

// ATT_FIND_BY_TYPE_VALUE_RSP_OPCODE  (0x07)
typedef struct att_find_by_type_value_rsp_parameter_tuple_s {
    uint16_t Found_Attribute_Handle;
    uint16_t Group_End_Handle;
} __attribute__((packed)) att_find_by_type_value_rsp_parameter_tuple_t;

typedef struct att_find_by_type_value_rsp_parameter_s {
    att_find_by_type_value_rsp_parameter_tuple_t tuple[1];
} __attribute__((packed)) att_find_by_type_value_rsp_parameter_t;

// ATT_READ_BY_TYPE_REQ_OPCODE  (0x08)
typedef struct att_read_by_type_req_parameter_s {
    uint16_t Starting_Handle;
    uint16_t Ending_Handle;
    uint8_t Attribute_Type[1];
} __attribute__((packed)) att_read_by_type_req_parameter_t;

// ATT_READ_BY_TYPE_RSP_OPCODE  (0x09)
typedef struct att_read_by_type_rsp_parameter_tuple_s {
    uint16_t Attribute_Handle;
    uint8_t Attribute_Value[1];
} __attribute__((packed)) att_read_by_type_rsp_parameter_tuple_t;

typedef struct att_read_by_type_rsp_parameter_s {
    uint8_t Length;
    att_read_by_type_rsp_parameter_tuple_t tuple[1];
} __attribute__((packed)) att_read_by_type_rsp_parameter_t;

// ATT_READ_REQ_OPCODE  (0x0A)
typedef struct att_read_req_parameter_s {
    uint16_t Attribute_Handle;
} __attribute__((packed)) att_read_req_parameter_t;

// ATT_READ_RSP_OPCODE  (0x0B)
typedef struct att_read_rsp_parameter_s {
    uint8_t Attribute_Value[1];
} __attribute__((packed)) att_read_rsp_parameter_t;

// ATT_READ_BLOB_REQ_OPCODE  (0x0C)
typedef struct att_read_blob_req_parameter_s {
    uint16_t Attribute_Handle;
    uint16_t Value_Offset;
} __attribute__((packed)) att_read_blob_req_parameter_t;

// ATT_READ_BLOB_RSP_OPCODE  (0x0D)
typedef struct att_read_blob_rsp_parameter_s {
    uint8_t Part_Attribute_Value[1];
} __attribute__((packed)) att_read_blob_rsp_parameter_t;

// ATT_READ_BY_GROUP_TYPE_REQ_OPCODE  (0x10)
typedef struct att_read_by_group_type_req_parameter_s {
    uint16_t Starting_Handle;
    uint16_t Ending_Handle;
    uint8_t Attribute_Group_Type[1];
} __attribute__((packed)) att_read_by_group_type_req_parameter_t;

// ATT_READ_BY_GROUP_TYPE_RSP_OPCODE  (0x11)
typedef struct att_read_by_group_type_rsp_parameter_tuple_s {
    uint16_t Attribute_Handle;
    uint16_t End_Group_Handle;
    uint8_t Attribute_Value[1];
} __attribute__((packed)) att_read_by_group_type_rsp_parameter_tuple_t;

typedef struct att_read_by_group_type_rsp_parameter_s {
    uint8_t Length;
    att_read_by_group_type_rsp_parameter_tuple_t tuple[1];
} __attribute__((packed)) att_read_by_group_type_rsp_parameter_t;

//  ATT_WRITE_REQ_OPCODE  (0x12)
typedef struct att_write_req_parameter_s {
    uint16_t Attribute_Handle;
    uint8_t Attribute_Value[1];
} __attribute__((packed)) att_write_req_parameter_t;

// ATT_WRITE_RSP_OPCODE  (0x13)
typedef struct att_write_rsp_parameter_s {
    uint16_t Attribute_Handle;
} __attribute__((packed)) att_write_rsp_parameter_t;

typedef struct att_handle_value_ntf_parameter_s {
    uint16_t Attribute_Handle;
    uint8_t Attribute_Value[1];
} __attribute__((packed)) att_handle_value_ntf_parameter_t;

typedef struct att_handle_value_ind_parameter_s {
    uint16_t Attribute_Handle;
    uint8_t Attribute_Value[1];
} __attribute__((packed)) att_handle_value_ind_parameter_t;

typedef struct att_handle_value_cfm_parameter_s {
    // nothing
} __attribute__((packed)) att_handle_value_cfm_parameter_t;

typedef union att_pdu_parameters_u {
    att_error_rsp_parameter_t error_rsp;
    att_exchange_mtu_req_parameter_t exchange_mtu_req;
    att_exchange_mtu_rsp_parameter_t exchange_mtu_rsp;
    att_find_information_req_parameter_t find_information_req;
    att_find_information_rsp_parameter_t find_information_rsp;
    att_find_by_type_value_req_parameter_t find_by_type_value_req;
    att_find_by_type_value_rsp_parameter_t find_by_type_value_rsp;
    att_read_by_type_req_parameter_t read_by_type_req;
    att_read_by_type_rsp_parameter_t read_by_type_rsp;
    att_read_req_parameter_t att_read_req;
    att_read_rsp_parameter_t att_read_rsp;
    att_read_blob_req_parameter_t att_read_blob_req;
    att_read_blob_rsp_parameter_t att_read_blob_rsp;
    att_read_by_group_type_req_parameter_t read_by_group_type_req;
    att_read_by_group_type_rsp_parameter_t read_by_group_type_rsp;
    att_write_req_parameter_t write_req;
    att_write_rsp_parameter_t write_rsp;
    att_handle_value_ntf_parameter_t handle_value_ntf;
    att_handle_value_ind_parameter_t handle_value_ind;
} __attribute__((packed)) att_pdu_parameters_t;

typedef struct att_pdu_s {
    uint8_t Attribute_Opcode;
    att_pdu_parameters_t parameters;
} __attribute__((packed)) att_pdu_t;

#endif  // _ATT_PDU_H