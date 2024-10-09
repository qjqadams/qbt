#ifndef _GATT_COMMON_H
#define _GATT_COMMON_H

#include "att_ui.h"
#include "gap_ui.h"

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

#define GATT_SERVER_KEY_CHARACTERISTIC_MAX_NUM  (16)

typedef void (*gatt_server_characteristic_value_written_cb_t)(uint8_t *value, uint8_t value_len, void *param);

typedef struct gatt_server_key_characteristic_s {
    uint8_t written;  // true: characteristic被写啦  false: characteristic未被写
    uint16_t characteristic_value_handle;
    uint16_t cccd_handle;
    gatt_server_characteristic_value_written_cb_t cb;
    void *param;
} __attribute__((packed)) gatt_server_key_characteristic_t;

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

typedef struct gatt_server_context_s {
    uint8_t att_context_handle;
    uint8_t gap_role_handle;
    gap_events_handler_node_t gap_events_handler_node;
    att_msg_node_t att_msg;
    gatt_server_key_characteristic_t *characteristic_in_handle;
    att_can_send_notification_node_t *notification_node;
    uint8_t characteristics_num;
    gatt_server_key_characteristic_t characteristics[GATT_SERVER_KEY_CHARACTERISTIC_MAX_NUM];
    // DEFINED GENERIC ATTRIBUTE PROFILE SERVICE
    gatt_service_definition_value_t server_definition;
    // Service Changed declaration
    gatt_characteristic_declaration_value_t service_changed_declaration;
    uint16_t service_changed_handle;
    service_change_value_t service_changed;
    gatt_client_characteristic_configuration_value_t sevice_change_ccc;
    // Client Supported Features declaration
    gatt_characteristic_declaration_value_t client_supported_features_declaration;
    client_supported_features_value_t client_supported_features;
    // Database Hash declaration
    gatt_characteristic_declaration_value_t database_hash_declaration;
    database_hash_value_t database_hash;
    // Server Supported Features declaration
    gatt_characteristic_declaration_value_t server_supported_features_declaration;
    server_supported_features_value_t server_supported_features;
} gatt_server_context_t;

typedef struct gatt_include_definition_value_s {
    uuid16_t Included_Service_Attribute_Handle;
    uint16_t End_Group_Handle;
    uint16_t Service_UUID;
} __attribute__((packed)) gatt_include_definition_value_t;

typedef struct gatt_characteristic_descriptor_param_s {
    uint8_t permissions;  // 仅当characteristic_user_description时使用
    uint8_t len;
    uint8_t *value_addr;
} gatt_characteristic_descriptor_param_t;

#endif  // _GATT_COMMON_H