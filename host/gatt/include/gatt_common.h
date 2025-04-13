#ifndef _GATT_COMMON_H
#define _GATT_COMMON_H

#include "att_ui.h"
#include "gap_ui.h"
#include "gatt_req.h"
#include "gatt_events.h"

// descriptor type
#define GATT_DESCRIPTOR_TYPE_NULL  (0x00)
#define GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_EXTENDED_PROPERTIES  (0x01)
#define GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_USER_DESCRIPTION  (0x02)
#define GATT_DESCRIPTOR_TYPE_CLIENT_CHARACTERISTIC_CONFIGURATION  (0x04)
#define GATT_DESCRIPTOR_TYPE_SERVER_CHARACTERISTIC_CONFIGURATION  (0x08)
#define GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_PRESENTATION_FORMAT  (0x10)
#define GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_AGGREGATE_FORMAT  (0x20)
// descriptor type mask
#define GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_EXTENDED_PROPERTIES_MASK (0x01)
#define GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_USER_DESCRIPTION_MASK  (0x02)
#define GATT_DESCRIPTOR_TYPE_CLIENT_CHARACTERISTIC_CONFIGURATION_MASK  (0x04)
#define GATT_DESCRIPTOR_TYPE_SERVER_CHARACTERISTIC_CONFIGURATION_MASK  (0x08)
#define GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_PRESENTATION_FORMAT_MASK  (0x10)
#define GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_AGGREGATE_FORMAT_MASK  (0x20)

// Characteristic Properties type
#define GATT_CHARACTERISTIC_PROPERTIES_BROADCAST  (0x01)
#define GATT_CHARACTERISTIC_PROPERTIES_READ  (0x02)
#define GATT_CHARACTERISTIC_PROPERTIES_WRITE_WITHOUT_RESPONSE  (0x04)
#define GATT_CHARACTERISTIC_PROPERTIES_WRITE  (0x08)
#define GATT_CHARACTERISTIC_PROPERTIES_NOTIFY  (0x10)
#define GATT_CHARACTERISTIC_PROPERTIES_INDICATE  (0x20)
#define GATT_CHARACTERISTIC_PROPERTIES_AUTHENTICATED_SIGNED_WRITES  (0x40)
#define GATT_CHARACTERISTIC_PROPERTIES_EXTENDED_PROPERTIES  (0x80)
// Characteristic Properties mask
#define GATT_CHARACTERISTIC_PROPERTIES_BROADCAST_MASK  (0x01)
#define GATT_CHARACTERISTIC_PROPERTIES_READ_MASK  (0x02)
#define GATT_CHARACTERISTIC_PROPERTIES_WRITE_WITHOUT_RESPONSE_MASK  (0x04)
#define GATT_CHARACTERISTIC_PROPERTIES_WRITE_MASK  (0x08)
#define GATT_CHARACTERISTIC_PROPERTIES_NOTIFY_MASK  (0x10)
#define GATT_CHARACTERISTIC_PROPERTIES_INDICATE_MASK  (0x20)
#define GATT_CHARACTERISTIC_PROPERTIES_AUTHENTICATED_SIGNED_WRITES_MASK  (0x40)
#define GATT_CHARACTERISTIC_PROPERTIES_EXTENDED_PROPERTIES_MASK  (0x80)

// Client Characteristic Configuration
#define GATT_CCCD_NOTIFICATION  (0x1)
#define GATT_CCCD_NOTIFICATION_MASK  (0x1)
#define GATT_CCCD_INDICATION  (0x2)
#define GATT_CCCD_INDICATION_MASK  (0x2)

#define GATT_CACHING_MAX_LEN  (2*1024)
#define GATT_CCCD_INFORMATION_MAX_NUM  (32)

typedef void (*gatt_characteristic_value_updated_cb_t)(gap_handle_t gap_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len, void *original_param, uint8_t by_local);

typedef struct gatt_service_definition_value_s {
    uuid16_t Service_UUID;
} __attribute__((packed)) gatt_service_definition_value_t;

typedef struct gatt_characteristic_declaration_value_s {
    uint8_t Characteristic_Properties;
    uint16_t Characteristic_Value_Attribute_Handle;
    uuid16_t Characteristic_UUID;
} __attribute__((packed)) gatt_characteristic_declaration_value_t;

typedef struct service_change_value_s {
    uint16_t start_of_range;
    uint16_t end_of_range;
} __attribute__((packed)) service_change_value_t;

typedef struct client_supported_features_value_s {
    uint8_t value;
} __attribute__((packed)) client_supported_features_value_t;

typedef struct database_hash_value_s {
    uint8_t value[16];
} __attribute__((packed)) database_hash_value_t;

typedef struct server_supported_features_value_s {
    uint8_t value;
} __attribute__((packed)) server_supported_features_value_t;


typedef struct gatt_characteristic_extended_properties_value_s {
    uint16_t Reliable_Write : 1;
    uint16_t Writable_Auxiliaries : 1;
    uint16_t : 14;
} __attribute__((packed)) gatt_characteristic_extended_properties_value_t;

typedef uint8_t *gatt_characteristic_user_description_value_t;

typedef struct gatt_client_characteristic_configuration_value_s {
    uint16_t Notification : 1;
    uint16_t Indication : 1;
    uint16_t : 14;
} __attribute__((packed)) gatt_client_characteristic_configuration_value_t;

typedef struct gatt_server_characteristic_configuration_value_s {
    uint16_t Broadcast : 1;
    uint16_t : 15;
} __attribute__((packed)) gatt_server_characteristic_configuration_value_t;

typedef struct gatt_characteristic_presentation_format_value_s {
    uint8_t Format;
    uint8_t Exponent;
    uint16_t Unit;
    uint8_t Name_Space;
    uint16_t Description;
} __attribute__((packed)) gatt_characteristic_presentation_format_value_t;

typedef uint16_t gatt_characteristic_aggregate_format_vuale_tuple_t;

typedef struct gatt_include_definition_value_s {
    uint16_t Included_Service_Attribute_Handle;
    uint16_t End_Group_Handle;
    uuid16_t Service_UUID;
} __attribute__((packed)) gatt_include_definition_value_t;

typedef struct gatt_characteristic_descriptor_param_s {
    uint8_t permissions;  // 仅当characteristic_user_description时使用
    uint8_t len;
    uint8_t *value_addr;
} gatt_characteristic_descriptor_param_t;

typedef struct gatt_caching_include_info_s {
    uint16_t Attribute_Handle;
    uint16_t Included_Service_Attribute_Handle;
    uint16_t End_Group_Handle;
    uuid_type_t uuid_type;
    uuid_t Service_UUID;
} __attribute__((packed)) gatt_caching_include_info_t;

typedef struct gatt_caching_characteristic_info_s {
    uint16_t Attribute_Handle;
    uint8_t Characteristic_Properties;
    uint16_t Characteristic_Value_Attribute_Handle;
    uint16_t Characteristic_Extended_Properties_Handle;
    uint16_t Characteristic_User_Description_Handle;
    uint16_t Client_Characteristic_Configuration_Handle;
    uint16_t Server_Characteristic_Configuration_Handle;
    uint16_t Characteristic_Presentation_Format_Handle;
    uint16_t Characteristic_Aggregate_Format_Handle;
    uuid_type_t uuid_type;
    uuid_t Characteristic_UUID;
} __attribute__((packed)) gatt_caching_characteristic_info_t;

typedef struct gatt_caching_service_info_s {
    uint16_t Attribute_Handle;
    uint16_t End_Group_Handle;
    uuid_type_t uuid_type;
    uuid_t Service_UUID;
    // 该服务所有include信息再caching中的位置
    uint16_t include_offset;
    uint16_t include_size;
    // 该服务所有characteristic信息再caching中的位置
    uint16_t characteristic_offset;
    uint16_t characteristic_size;
} __attribute__((packed)) gatt_caching_service_info_t;

typedef enum gatt_connection_state_s {
    GATT_CONNECTION_STATE_CLOSED,
    GATT_CONNECTION_STATE_SERVICES_DISCOVER,
    GATT_CONNECTION_STATE_INCLUDED_SERVICES_DISCOVER,
    GATT_CONNECTION_STATE_CHARACTERISTICS_DISCOVER,
    GATT_CONNECTION_STATE_DESCRIPTOR_DISCOVER,
    GATT_CONNECTION_STATE_OPENED,
} gatt_connection_state_t;

typedef struct gatt_connection_resource_s {
    node_t *next;
    gatt_connection_state_t state;
    gap_handle_t gap_handle;
    att_connection_resource_t att_connection_resource;
    // The Attribute information that shall be cached by a client is the Attribute
    // Handles of all server attributes and the GATT service characteristics values.
    uint8_t caching[GATT_CACHING_MAX_LEN];  // Attribute caching
    uint8_t caching_service_num;
    uint16_t service_index_being_searched;
    uint16_t include_offset_being_read;
    uint16_t characteristic_offset_being_found;
    //  Each client has its own instantiation of the Client Characteristic Configuration. 
    //  Reads of the Client Characteristic Configuration only shows the configuration for 
    //  that client and writes only affect the configuration of that client.
    uint8_t cccd_value[GATT_CCCD_INFORMATION_MAX_NUM];
    uint8_t cccd_value_index_in_process;
    uint8_t *cccd_value_in_process;
    att_req_t client_att_req;  // 用于客户端读写远端
    att_req_t server_att_req;  // 用于服务器Notification和Indication远端
    node_t *req_list;
    gatt_req_t *req_in_process;
} gatt_connection_resource_t;

#endif  // _GATT_COMMON_H