#ifndef _HCI_CMD_PACKET_H
#define _HCI_CMD_PACKET_H

#include <stdint.h>
#include "hci_cmd_opcode.h"

typedef struct hci_cmd_packet_header_s {
    uint16_t OpCode;  // hci_cmd_code_t
    uint8_t Parameter_Total_Length;
} __attribute__((packed)) hci_cmd_packet_header_t;

//HCI_SET_EVENT_MASK_OPCODE  (0x0001 | (0x03 << 10))
typedef struct HCI_Set_Event_Mask_s {
    uint8_t Event_Mask[8];
} __attribute__((packed)) HCI_Set_Event_Mask_t;

//HCI_RESET_OPCODE  (0x0003 | (0x03 << 10))
typedef struct HCI_Reset_s {
} __attribute__((packed)) HCI_Reset_t;

// HCI_HOST_BUFFER_SIZE_OPCODE = (0x0033 | 0x03 << 10)
typedef struct HCI_Host_Buffer_Size_s {
    uint16_t Host_ACL_Data_Packet_Length;
    uint8_t Host_Synchronous_Data_Packet_Length;
    uint16_t Host_Total_Num_ACL_Data_Packets;
    uint16_t Host_Total_Num_Synchronous_Data_Packets;
} __attribute__((packed)) HCI_Host_Buffer_Size_t;

// HCI_READ_BD_ADDR_OPCODE = (0x0009 | 0x04 << 10)
typedef struct HCI_Read_BD_ADDR_s {
} __attribute__((packed)) HCI_Read_BD_ADDR_t;

// HCI_LE_SET_EVENT_MASK_OPCODE = (0x0001 | 0x08 << 10),
typedef struct HCI_LE_Set_Event_Mask_s {
    uint8_t LE_Event_Mask[8];
} __attribute__((packed)) HCI_LE_Set_Event_Mask_t;

// HCI_LE_READ_LOCAL_SUPPORTED_FEATURES_OPCODE = (0x0003 | 0x08 << 10)
typedef struct HCI_LE_Read_Local_Supported_Features_s {
} __attribute__((packed)) HCI_LE_Read_Local_Supported_Features_t;

// HCI_LE_READ_SUPPORTED_STATES  (0x001C | (0x08 << 10))
typedef struct HCI_LE_Read_Supported_States_s {
} __attribute__((packed)) HCI_LE_Read_Supported_States_t;

// HCI_LE_LONG_TERM_KEY_REQUEST_REPLY = (0x001A | (0x08 << 10))
typedef struct HCI_LE_Long_Term_Key_Request_Reply_s {
    uint16_t Connection_Handle;
    uint8_t Long_Term_Key[16];
} __attribute__((packed)) HCI_LE_Long_Term_Key_Request_Reply_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V1_OPCODE = (0x0036 | (0x08 << 10))
#define OWN_ADDRESS_TYPE_PUBLIC_DEVICE_ADDRESS  (0x00)
#define OWN_ADDRESS_TYPE_RANDOM_DEVICE_ADDRESS  (0x01)
#define OWN_ADDRESS_TYPE_PUBLIC_IDENTITY_ADDRESS  (0x02)
#define OWN_ADDRESS_TYPE_RANDOM_IDENTITY_ADDRESS  (0x03)
typedef struct HCI_LE_Set_Extended_Advertising_Parameters_v1_s {
    uint8_t Advertising_Handle;
    uint16_t Advertising_Event_Properties;
    uint8_t Primary_Advertising_Interval_Min[3];
    uint8_t Primary_Advertising_Interval_Max[3];
    uint8_t Primary_Advertising_Channel_Map;
    uint8_t Own_Address_Type;
    uint8_t Peer_Address_Type;
    uint8_t Peer_Address[6];
    uint8_t Advertising_Filter_Policy;
    uint8_t Advertising_TX_Power;
    uint8_t Primary_Advertising_PHY;
    uint8_t Secondary_Advertising_Max_Skip;
    uint8_t Secondary_Advertising_PHY;
    uint8_t Advertising_SID;
    uint8_t Scan_Request_Notification_Enable;
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Parameters_v1_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE = (0x0037 | (0x08 << 10)),
typedef struct HCI_LE_Set_Extended_Advertising_Data_s {
    uint8_t Advertising_Handle;
    uint8_t Operation;
    uint8_t Fragment_Preference;
    uint8_t Advertising_Data_Length;
    uint8_t Advertising_Data[1];
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Data_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_DATA_OPCODE = (0x0037 | (0x08 << 10)),
typedef struct HCI_LE_Set_Extended_Advertising_Data_0_s {
    uint8_t Advertising_Handle;
    uint8_t Operation;
    uint8_t Fragment_Preference;
    uint8_t Advertising_Data_Length;
    uint8_t *Advertising_Data;
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Data_0_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_ENABLE  (0x0039 | (0x08 << 10))
typedef struct HCI_LE_Set_Extended_Advertising_Enable_Set_s {
    uint8_t Advertising_Handle;
    uint16_t Duration;
    uint8_t Max_Extended_Advertising_Events;
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Enable_Set_t;

typedef struct HCI_LE_Set_Extended_Advertising_Enable_s {
    uint8_t Enable;
    uint8_t Num_Sets;
    HCI_LE_Set_Extended_Advertising_Enable_Set_t Sets[1];
}__attribute__((packed)) HCI_LE_Set_Extended_Advertising_Enable_t;

typedef struct HCI_LE_Set_Extended_Advertising_Enable_0_s {
    uint8_t Enable;
    uint8_t Num_Sets;
    HCI_LE_Set_Extended_Advertising_Enable_Set_t *Sets;
}__attribute__((packed)) HCI_LE_Set_Extended_Advertising_Enable_0_t;

// HCI_LE_READ_BUFFER_SIZE_V2_OPCODE = (0x0060 | (0x08 << 10)),
typedef struct HCI_LE_Read_Buffer_Size_v2_s {
}__attribute__((packed)) HCI_LE_Read_Buffer_Size_v2_t;

// HCI_LE_SET_HOST_FEATURE_OPCODE = (0x0074) | (0x08 << 10),
typedef struct HCI_LE_Set_Host_Feature_s {
    uint8_t Bit_Number;
    uint8_t Bit_Value;
} __attribute__((packed)) HCI_LE_Set_Host_Feature_t;

// HCI_LE_SET_EXTENDED_ADVERTISING_PARAMETERS_V2_OPCODE = (0x007F | (0x08 << 10))
typedef struct HCI_LE_Set_Extended_Advertising_Parameters_v2_s {
    uint8_t Advertising_Handle;
    uint16_t Advertising_Event_Properties;
    uint8_t Primary_Advertising_Interval_Min[3];
    uint8_t Primary_Advertising_Interval_Max[3];
    uint8_t Primary_Advertising_Channel_Map;
    uint8_t Own_Address_Type;
    uint8_t Peer_Address_Type;
    uint8_t Peer_Address[6];
    uint8_t Advertising_Filter_Policy;
    uint8_t Advertising_TX_Power;
    uint8_t Primary_Advertising_PHY;
    uint8_t Secondary_Advertising_Max_Skip;
    uint8_t Secondary_Advertising_PHY;
    uint8_t Advertising_SID;
    uint8_t Scan_Request_Notification_Enable;
    uint8_t Primary_Advertising_PHY_Options;
    uint8_t Secondary_Advertising_PHY_Options;
} __attribute__((packed)) HCI_LE_Set_Extended_Advertising_Parameters_v2_t;

typedef union hci_cmd_param_u {
    HCI_Set_Event_Mask_t HCI_Set_Event_Mask;
    HCI_Reset_t HCI_Reset;
    HCI_Host_Buffer_Size_t HCI_Host_Buffer_Size;
    HCI_Read_BD_ADDR_t HCI_Read_BD_ADDR;
    HCI_LE_Set_Event_Mask_t HCI_LE_Set_Event_Mask;
    HCI_LE_Read_Local_Supported_Features_t HCI_LE_Read_Local_Supported_Features;
    HCI_LE_Read_Supported_States_t HCI_LE_Read_Supported_States;
    HCI_LE_Long_Term_Key_Request_Reply_t HCI_LE_Long_Term_Key_Request_Reply;
    HCI_LE_Set_Extended_Advertising_Parameters_v1_t HCI_LE_Set_Extended_Advertising_Parameters_v1;
    HCI_LE_Set_Extended_Advertising_Data_t HCI_LE_Set_Extended_Advertising_Data;
    HCI_LE_Set_Extended_Advertising_Data_0_t HCI_LE_Set_Extended_Advertising_Data_0;
    HCI_LE_Set_Extended_Advertising_Enable_t HCI_LE_Set_Extended_Advertising_Enable;
    HCI_LE_Set_Extended_Advertising_Enable_0_t HCI_LE_Set_Extended_Advertising_Enable_0;
    HCI_LE_Read_Buffer_Size_v2_t HCI_LE_Read_Buffer_Size_v2;
    HCI_LE_Set_Host_Feature_t HCI_LE_Set_Host_Feature;
    HCI_LE_Set_Extended_Advertising_Parameters_v2_t HCI_LE_Set_Extended_Advertising_Parameters_v2;
} __attribute__((packed)) hci_cmd_param_t;

typedef struct hci_cmd_packet_s {
    hci_cmd_packet_header_t header;
    hci_cmd_param_t Parameter;
} __attribute__((packed)) hci_cmd_packet_t;


#endif //_HCI_CMD_PACKET_H