#ifndef _HCI_EVENT_PACKET_H
#define _HCI_EVENT_PACKET_H

#include <stdint.h>
#include "hci_cmd_opcode.h"
#include "bt_error_code.h"  // for Status

// event code
typedef enum hci_event_code_s {
    HCI_DISCONNECTION_COMPLETE_EVENT_CODE = 0x05,
    HCI_ENCRYPTION_CHANGE_V1_CODE = 0x08,
    HCI_COMMAND_COMPLETE_EVENT_CODE = 0x0E,
    HCI_COMMAND_STATUS_EVENT_CODE = 0x0F,
    HCI_HARDWARE_ERROR_EVENT_CODE = 0x10,
    HCI_NUMBER_OF_COMPLETED_PACKET_CODE = 0x13,
    HCI_META_EVENT_CODE = 0x3E,
} hci_event_code_t;

// event header
typedef struct hci_event_packet_header_s {
    uint8_t Event_Code;  // hci_event_code_t
    uint8_t Parameter_Total_Length;
} __attribute__((packed)) hci_event_packet_header_t;

// event parameters
// HCI_DISCONNECTION_COMPLETE_EVENT_CODE = 0x05
typedef struct HCI_Disconnection_Complete_s {
    uint8_t Status;
    uint16_t Connection_Handle;
    uint16_t Reason;
} __attribute__((packed)) HCI_Disconnection_Complete_t;

// HCI_ENCRYPTION_CHANGE_V1_CODE = 0x08
typedef struct HCI_Encryption_Change_v1_s {
    uint8_t Status;
    uint16_t Connection_Handle;
    uint8_t Encryption_Enabled;
} __attribute__((packed)) HCI_Encryption_Change_v1_t;

// HCI_COMMAND_COMPLETE_EVENT_CODE = 0x0E
//HCI_SET_EVENT_MASK_OPCODE  (0x0001 | (0x03 << 10))
typedef struct HCI_Set_Event_Mask_Return_s {
    uint8_t Status;
} __attribute__((packed)) HCI_Set_Event_Mask_Return_t;

//HCI_RESET_OPCODE  (0x0003 | (0x03 << 10))
typedef struct HCI_Reset_Return_s {
    uint8_t Status;
} __attribute__((packed)) HCI_Reset_Return_t;

//HCI_HOST_BUFFER_SIZE_OPCODE  (0x0033 | (0x03 << 10))
typedef struct HCI_Host_Buffer_Size_Return_s {
    uint8_t Status;
} __attribute__((packed)) HCI_Host_Buffer_Size_Return_t;

// HCI_READ_BD_ADDR_OPCODE = (0x0009 | 0x04 << 10)
typedef struct HCI_Read_BD_ADDR_Return_s {
    uint8_t Status;
    uint8_t BD_ADDR[6];
} __attribute__((packed)) HCI_Read_BD_ADDR_Return_t;

// HCI_LE_SET_EVENT_MASK_OPCODE = (0x0001 | 0x08 << 10),
typedef struct HCI_LE_Set_Event_Mask_Return_s {
    uint8_t Status;
} __attribute__((packed)) HCI_LE_Set_Event_Mask_Return_t;

// HCI_LE_READ_LOCAL_SUPPORTED_FEATURES_OPCODE = (0x0003 | 0x08 << 10)
typedef struct HCI_LE_Read_Local_Supported_Features_Return_s {
    uint8_t Status;
    uint8_t LE_Features[8];
} __attribute__((packed)) HCI_LE_Read_Local_Supported_Features_Return_t;

// HCI_LE_READ_SUPPORTED_STATES  (0x001C | (0x08 << 10))
typedef struct HCI_LE_Read_Supported_States_Return_s {
    uint8_t Status;
    uint8_t LE_States[8];
} __attribute__((packed)) HCI_LE_Read_Supported_States_Return_t;

// HCI_LE_LONG_TERM_KEY_REQUEST_REPLY = (0x001A | (0x08 << 10))
typedef struct HCI_LE_Long_Term_Key_Request_Reply_Return_s {
    uint8_t Status;
    uint16_t Connection_Handle;
} __attribute__((packed)) HCI_LE_Long_Term_Key_Request_Reply_Return_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE = (0x0036 | (0x08 << 10)),
typedef struct HCI_LE_Set_Extended_Advertising_Parameters_v1_Return_s {
    uint8_t Status;
    uint8_t Selected_TX_Power;
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Parameters_Return_v1_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE = (0x0037 | (0x08 << 10)),
typedef struct HCI_LE_Set_Extended_Advertising_Data_Return_s {
    uint8_t Status;
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Data_Return_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE_OPCODE = (0x0039 | (0x08 << 10))
typedef struct HCI_LE_Set_Extended_Advertising_Enable_Return_s {
    uint8_t Status;
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Enable_Return_t;

// HCI_LE_READ_BUFFER_SIZE_V2_OPCODE = (0x0060 | (0x08 << 10)),
typedef struct HCI_LE_Read_Buffer_Size_v2_Return_s {
    uint8_t Status;
    uint16_t LE_ACL_Data_Packet_Length;
    uint8_t Total_Num_LE_ACL_Data_Packets;
    uint16_t ISO_Data_Packet_Length;
    uint8_t Total_Num_ISO_Data_Packets;
} __attribute__((packed)) HCI_LE_Read_Buffer_Size_v2_Return_t;

// HCI_LE_SET_HOST_FEATURE_OPCODE = (0x0074) | (0x08 << 10),
typedef struct HCI_LE_Set_Host_Feature_Return_s {
    uint8_t Status;
} __attribute__((packed)) HCI_LE_Set_Host_Feature_Return_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V2_OPCODE = (0x007F | (0x08 << 10))
typedef struct HCI_LE_Set_Extended_Advertising_Parameters_v2_Return_s {
    uint8_t Status;
    uint8_t Selected_TX_Power;
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Parameters_Return_v2_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V2_OPCODE = (0x007F | (0x08 << 10))
typedef struct HCI_LE_Return_s {
    uint8_t Status;
} __attribute__((packed)) HCI_LE_Return_t;

typedef union Return_Parameters_u {
    HCI_Set_Event_Mask_Return_t HCI_Set_Event_Mask_Return;
    HCI_Reset_Return_t HCI_Reset_Return;
    HCI_Host_Buffer_Size_Return_t HCI_Host_Buffer_Size_Return;
    HCI_Read_BD_ADDR_Return_t HCI_Read_BD_ADDR_Return;
    HCI_LE_Set_Event_Mask_Return_t HCI_LE_Set_Event_Mask_Return;
    HCI_LE_Read_Local_Supported_Features_Return_t HCI_LE_Read_Local_Supported_Features_Return;
    HCI_LE_Read_Supported_States_Return_t HCI_LE_Read_Supported_States_Return;
    HCI_LE_Set_Extended_Advertising_Data_Return_t HCI_LE_Set_Extended_Advertising_Data_Return;
    HCI_LE_Set_Extended_Advertising_Enable_Return_t HCI_LE_Set_Extended_Advertising_Enable_Return;
    HCI_LE_Read_Buffer_Size_v2_Return_t HCI_LE_Read_Buffer_Size_v2_Return;
    HCI_LE_Set_Host_Feature_Return_t HCI_LE_Set_Host_Feature_Return;
    HCI_LE_Set_Extended_Advertising_Parameters_Return_v2_t HCI_LE_Set_Extended_Advertising_Parameters_Return;
    HCI_LE_Return_t HCI_LE_Return;
} __attribute__((packed)) Return_Parameters_t;

typedef struct HCI_Command_Complete_s {
    uint8_t Num_HCI_Command_Packets;
    uint16_t Command_Opcode;  // hci_cmd_code_t
    Return_Parameters_t Return_Parameters;
}__attribute__((packed)) HCI_Command_Complete_t;

// HCI_COMMAND_STATUS_EVENT_CODE = 0x0F
typedef struct HCI_Command_Status_s {
    uint8_t Status;
    uint8_t Num_HCI_Command_Packets;
    uint16_t Command_Opcode;
} __attribute__((packed)) HCI_Command_Status_t;

// HCI_HARDWARE_ERROR_EVENT_CODE = 0x10
typedef struct HCI_Hardware_Error_s {
    uint8_t Hardware_Code;
} __attribute__((packed)) HCI_Hardware_Error_t;

// HCI_NUMBER_OF_COMPLETED_PACKET_CODE = 0x13
typedef struct HCI_Number_Of_Completed_Packet_Tuple_s {
    uint16_t Connection_Handle;
    uint16_t Num_Completed_Packets;
} __attribute__((packed)) HCI_Number_Of_Completed_Packet_Tuple_t;

typedef struct HCI_Number_Of_Completed_Packet_s {
    uint8_t Num_Handles;
    HCI_Number_Of_Completed_Packet_Tuple_t Tuple[1];
} __attribute__((packed)) HCI_Number_Of_Completed_Packet_t;

// HCI_META_EVENT_CODE = 0x3E
// Subevent_Code
typedef enum hci_subevent_code_s {
    HCI_LE_CONNECTION_COMPLETE_SUBEVENT_CODE = 0x01,
    HCI_LE_LONG_TERM_KEY_REQUEST_SUBEVENT_CODE = 0x05,
    HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE = 0x0A,
    HCI_LE_ADVERTISING_SET_TERMINATED_SUBEVENT_CODE = 0x12,
    HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_SUBEVENT_CODE = 0x29,
} hci_subevent_code_t;

// HCI_LE_CONNECTION_COMPLETE_SUBEVENT_CODE = 0x01
typedef struct HCI_LE_Connection_Complete_s {
    uint8_t Subevent_Code;
    uint8_t Status;
    uint16_t Connection_Handle;
    uint8_t Role;
    uint8_t Peer_Address_Type;
    uint8_t Peer_Address[6];
    uint16_t Connection_Interval;
    uint16_t Peripheral_Latency;
    uint16_t Supervision_Timeout;
    uint8_t Central_Clock_Accuracy;
} __attribute__((packed)) HCI_LE_Connection_Complete_t;

// HCI_LE_LONG_TERM_KEY_REQUEST_SUBEVENT_CODE = 0x05
typedef struct HCI_LE_Long_Term_Key_Request_s {
    uint8_t Subevent_Code;
    uint16_t Connection_Handle;
    uint8_t Random_Number[8];
    uint8_t Encrypted_Diversifier[2];
} __attribute__((packed)) HCI_LE_Long_Term_Key_Request_t;

// HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE = 0x0A
#define CONNECTION_IS_CENTRAL  (0)
#define CONNECTION_IS_PERIPHERAL  (1)
typedef struct HCI_LE_Enhanced_Connection_Complete_v1_s {
    uint8_t Subevent_Code;
    uint8_t Status;
    uint16_t Connection_Handle;
    uint8_t Role;
    uint8_t Peer_Address_Type;
    uint8_t Peer_Address[6];
    uint8_t Local_Resolvable_Private_Address[6];
    uint8_t Peer_Resolvable_Private_Address[6];
    uint16_t Connection_Interval;
    uint16_t Peripheral_Latency;
    uint16_t Supervision_Timeout;
    uint8_t Central_Clock_Accuracy;
} __attribute__((packed)) HCI_LE_Enhanced_Connection_Complete_v1_t;

// HCI_LE_ADVERTISING_SET_TERMINATED_SUBEVENT_CODE = 0x12
typedef struct HCI_LE_Advertising_Set_Terminated_s {
    uint8_t Subevent_Code;
    uint8_t Status;
    uint8_t Advertising_Handle;
    uint16_t Connection_Handle;
    uint8_t Num_Completed_Extended_Advertising_Events;
} __attribute__((packed)) HCI_LE_Advertising_Set_Terminated_t;

// HCI_LE_ENHANCED_CONNECTION_COMPLETE_V2_SUBEVENT_CODE = 0x29
typedef struct HCI_LE_Enhanced_Connection_Complete_v2_t {
    uint8_t Subevent_Code;
    uint8_t Status;
    uint16_t Connection_Handle;
    uint8_t Role;
    uint8_t Peer_Address_Type;
    uint8_t Peer_Address[6];
    uint8_t Local_Resolvable_Private_Address[6];
    uint8_t Peer_Resolvable_Private_Address[6];
    uint16_t Connection_Interval;
    uint16_t Peripheral_Latency;
    uint16_t Supervision_Timeout;
    uint8_t Central_Clock_Accuracy;
    uint8_t Advertising_Handle;
    uint16_t Sync_Handle;
} __attribute__((packed)) HCI_LE_Enhanced_Connection_Complete_v2_t;

typedef struct HCI_LE_Meta_event_s {
    uint8_t Subevent_Code;  // hci_subevent_code_t
    uint8_t Other_Parameters[1];
} __attribute__((packed)) HCI_LE_Meta_event_t;

typedef union hci_event_param_u {
    HCI_Disconnection_Complete_t HCI_Disconnection_Complete;
    HCI_Encryption_Change_v1_t HCI_Encryption_Change_v1;
    HCI_Command_Complete_t HCI_Command_Complete;
    HCI_Command_Status_t HCI_Command_Status;
    HCI_Hardware_Error_t HCI_Hardware_Error;
    HCI_Number_Of_Completed_Packet_t HCI_Number_Of_Completed_Packet;
    HCI_LE_Meta_event_t HCI_LE_Meta_event;
    HCI_LE_Connection_Complete_t HCI_LE_Connection_Complete;
    HCI_LE_Long_Term_Key_Request_t HCI_LE_Long_Term_Key_Request;
    HCI_LE_Enhanced_Connection_Complete_v1_t HCI_LE_Enhanced_Connection_Complete_v1;
    HCI_LE_Advertising_Set_Terminated_t HCI_LE_Advertising_Set_Terminated;
    HCI_LE_Enhanced_Connection_Complete_v2_t HCI_LE_Enhanced_Connection_Complete_v2;
} __attribute__((packed)) hci_event_param_t;

// event packet
typedef struct hci_event_packet_s {
    hci_event_packet_header_t header;
    hci_event_param_t Event_Parameter;
} __attribute__((packed)) hci_event_packet_t;

#endif //_HCI_EVENT_PACKET_H