#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gatt_common.h"
#include "assigned_numbers.h"
#include "att_ui.h"
#include "att_db_ui.h"

// Client Supported Features bit assignments
#define CLIENT_SUPPORTED_FEATURES_ROBUST_CACHING  (0x01)
#define CLIENT_SUPPORTED_FEATURES_ENHANCED_ATT_BEARER  (0x02)
#define CLIENT_SUPPORTED_FEATURES_MULTIPLE_HANDLE_VALUE_NOTIFICATIONS  (0x04)
// Client Supported Features bit mask
#define CLIENT_SUPPORTED_FEATURES_ROBUST_CACHING_MASK  (0x01)
#define CLIENT_SUPPORTED_FEATURES_ENHANCED_ATT_BEARER_MASK  (0x02)
#define CLIENT_SUPPORTED_FEATURES_MULTIPLE_HANDLE_VALUE_NOTIFICATIONS_MASK  (0x04)

// Server Supported Features bit assignments
#define SERVER_SUPPORTED_FEATURES_EATT_SUPPORTED  (0x01)
// Server Supported Features bit mask
#define SERVER_SUPPORTED_FEATURES_EATT_SUPPORTED_MASK  (0x01)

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

service_change_value_t service_changed = {0};
gatt_client_characteristic_configuration_value_t sevice_change_ccc = {0};
client_supported_features_value_t client_supported_features = {0};
database_hash_value_t database_hash = {0};
server_supported_features_value_t server_supported_features = {0};

uint16_t gatt_permary_service_define(uuid16_t service_uuid)
{
    attribute_value_access_t access = {0};
    gatt_service_definition_value_t *value = NULL;

    access.access_mode = ATT_ACCESS_MODE_DIRECTLY;
    access.u.directly.len = sizeof(gatt_service_definition_value_t);
    value = (gatt_service_definition_value_t *)access.u.directly.value;
    value->Service_UUID = service_uuid;
    return att_db_attribute_add(UUID16_PRIMARY_SERVICE, ATT_PERMISSIONS_READABLE, &access);
}

uint16_t gatt_include_define(uint16_t service_handle, uint16_t end_group_handle, uuid16_t service_uuid)
{
    attribute_value_access_t access = {0};
    gatt_include_definition_value_t *value = NULL;

    access.access_mode = ATT_ACCESS_MODE_DIRECTLY;
    access.u.directly.len = sizeof(gatt_include_definition_value_t);
    value = (gatt_include_definition_value_t *)access.u.directly.value;
    value->Included_Service_Attribute_Handle = service_handle;
    value->End_Group_Handle = end_group_handle;
    value->Service_UUID = service_uuid;
    return att_db_attribute_add(UUID16_PRIMARY_SERVICE, ATT_PERMISSIONS_READABLE, &access);
}

uint16_t gatt_characteristic_definition(uint8_t properties, uuid16_t characteristic_uuid
    , attribute_value_access_t *characteristic_access, uint8_t characteristic_value_permissions
    , uint8_t descriptors_types, gatt_characteristic_descriptor_param_t *descriptors_param)
{
    uint16_t characteristic_handle = 0;
    uint16_t characteristic_value_handle = 0;
    attribute_value_access_t access = {0};
    gatt_characteristic_declaration_value_t *characteristic_declaration_value = NULL;
    
    access.access_mode = ATT_ACCESS_MODE_DIRECTLY;
    access.u.directly.len = sizeof(gatt_characteristic_declaration_value_t);
    characteristic_handle = att_db_attribute_add(UUID16_CHARACTERISTIC, ATT_PERMISSIONS_READABLE, &access);
    characteristic_value_handle = att_db_attribute_add(characteristic_uuid, characteristic_value_permissions, characteristic_access);
    characteristic_declaration_value = (gatt_characteristic_declaration_value_t *)access.u.directly.value;
    characteristic_declaration_value->Characteristic_Properties = properties;
    characteristic_declaration_value->Characteristic_Value_Attribute_Handle = characteristic_value_handle;
    characteristic_declaration_value->Characteristic_UUID = characteristic_uuid;
    att_db_attribute_value_write(characteristic_handle, 0, sizeof(gatt_characteristic_declaration_value_t), (uint8_t *)characteristic_declaration_value);
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_EXTENDED_PROPERTIES_MASK) {
        access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
        access.u.by_addr.len = sizeof(gatt_characteristic_extended_properties_value_t);
        access.u.by_addr.addr = descriptors_param->value_addr;
        att_db_attribute_add(UUID16_CHARACTERISTIC_EXTENDED_PROPERTIES, ATT_PERMISSIONS_READABLE, &access);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_USER_DESCRIPTION_MASK) {
        access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
        access.u.by_addr.len = descriptors_param->len;
        access.u.by_addr.addr = descriptors_param->value_addr;
        att_db_attribute_add(UUID16_CHARACTERISTIC_USER_DESCRIPTION, descriptors_param->permissions, &access);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CLIENT_CHARACTERISTIC_CONFIGURATION) {
        access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
        access.u.by_addr.len = sizeof(gatt_client_characteristic_configuration_value_t);
        access.u.by_addr.addr = descriptors_param->value_addr;
        att_db_attribute_add(UUID16_CLIENT_CHARACTERISTIC_CONFIGURATION, ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE | ATT_PERMISSIONS_AUTHENTICATION, &access);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_SERVER_CHARACTERISTIC_CONFIGURATION) {
        access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
        access.u.by_addr.len = sizeof(gatt_server_characteristic_configuration_value_t);
        access.u.by_addr.addr = descriptors_param->value_addr;
        att_db_attribute_add(UUID16_SERVER_CHARACTERISTIC_CONFIGURATION, ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE | ATT_PERMISSIONS_AUTHENTICATION, &access);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_PRESENTATION_FORMAT) {
        access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
        access.u.by_addr.len = sizeof(gatt_characteristic_presentation_format_value_t);
        access.u.by_addr.addr = descriptors_param->value_addr;
        att_db_attribute_add(UUID16_CHARACTERISTIC_PRESENTATION_FORMAT, ATT_PERMISSIONS_READABLE, &access);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_AGGREGATE_FORMAT) {
        access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
        access.u.by_addr.len = descriptors_param->len;
        access.u.by_addr.addr = descriptors_param->value_addr;
        att_db_attribute_add(UUID16_CHARACTERISTIC_AGGREGATE_FORMAT, ATT_PERMISSIONS_READABLE, &access);
        descriptors_param++;
    }
    return characteristic_handle;
}

static uint8_t gatt_service_changed_access_cb(att_access_type_t type, att_access_cb_param_t *access_cb_param, void *original_param)
{
    uint8_t ret = false;

    if(type == ATT_ACCESS_TYPE_READ_VALUE_INFO) {
        *access_cb_param->read_value_info.value_len = sizeof(service_changed);
        *access_cb_param->read_value_info.value_ptr = (uint8_t *)&service_changed;
        ret = true;
    }
    else if(type == ATT_ACCESS_TYPE_READ_VALUE) {
        if((access_cb_param->read_value.offset < sizeof(service_changed)) && ((access_cb_param->read_value.offset + access_cb_param->read_value.len) <= sizeof(service_changed))) {
            memcpy(access_cb_param->read_value.value, (uint8_t *)&service_changed + access_cb_param->read_value.offset, access_cb_param->read_value.len);
            ret = true;
        }
        else {
            DBG_WPRINTF("offset=0x%x len=0x%x sizeof(service_changed)=0x%x\n", access_cb_param->read_value.offset, access_cb_param->read_value.len, sizeof(service_changed));
        }
    }
    else {
        DBG_EPRINTF("Unsupported access type=0x%x\r\n", type);
    }
    return ret;
}

static uint8_t gatt_client_supported_features_access_cb(att_access_type_t type, att_access_cb_param_t *access_cb_param, void *original_param)
{
    uint8_t ret = false;

    if(type == ATT_ACCESS_TYPE_READ_VALUE_INFO) {
        *access_cb_param->read_value_info.value_len = sizeof(client_supported_features);
        *access_cb_param->read_value_info.value_ptr = (uint8_t *)&client_supported_features;
        ret = true;
    }
    else if(type == ATT_ACCESS_TYPE_READ_VALUE) {
        if((access_cb_param->read_value.offset < sizeof(client_supported_features)) && ((access_cb_param->read_value.offset + access_cb_param->read_value.len) <= sizeof(client_supported_features))) {
            memcpy(access_cb_param->read_value.value, (uint8_t *)&client_supported_features + access_cb_param->read_value.offset, access_cb_param->read_value.len);
            ret = true;
        }
        else {
            DBG_WPRINTF("offset=0x%x len=0x%x sizeof(client_supported_features)=0x%x\n", access_cb_param->read_value.offset, access_cb_param->read_value.len, sizeof(client_supported_features));
        }
    }
    else if(type == ATT_ACCESS_TYPE_WRITE_VALUE) {
        if((access_cb_param->write_value.offset < sizeof(client_supported_features)) && ((access_cb_param->write_value.offset + access_cb_param->write_value.len) <= sizeof(client_supported_features))) {
            memcpy((uint8_t *)&client_supported_features + access_cb_param->write_value.offset, access_cb_param->write_value.value, access_cb_param->write_value.len);
            ret = true;
        }
        else {
            DBG_WPRINTF("offset=0x%x len=0x%x sizeof(client_supported_features)=0x%x\n", access_cb_param->read_value.offset, access_cb_param->read_value.len, sizeof(client_supported_features));
        }
    }
    else {
        DBG_EPRINTF("Unsupported access type=0x%x\r\n", type);
    }
    return ret;
}

static uint8_t gatt_database_hash_access_cb(att_access_type_t type, att_access_cb_param_t *access_cb_param, void *original_param)
{
    uint8_t ret = false;

    if(type == ATT_ACCESS_TYPE_READ_VALUE_INFO) {
        *access_cb_param->read_value_info.value_len = sizeof(database_hash);
        *access_cb_param->read_value_info.value_ptr = (uint8_t *)&database_hash;
        ret = true;
    }
    else if(type == ATT_ACCESS_TYPE_READ_VALUE) {
        if((access_cb_param->read_value.offset < sizeof(database_hash)) && ((access_cb_param->read_value.offset + access_cb_param->read_value.len) <= sizeof(database_hash))) {
            memcpy(access_cb_param->read_value.value, (uint8_t *)&database_hash + access_cb_param->read_value.offset, access_cb_param->read_value.len);
            ret = true;
        }
        else {
            DBG_WPRINTF("offset=0x%x len=0x%x sizeof(client_supported_features)=0x%x\n", access_cb_param->read_value.offset, access_cb_param->read_value.len, sizeof(database_hash));
        }
    }
    else {
        DBG_EPRINTF("Unsupported access type=0x%x\r\n", type);
    }
    return ret;
}

static void gatt_service_add(void)
{
    attribute_value_access_t access = {0};
    gatt_characteristic_descriptor_param_t descriptors_param[1];

    // add att group type
    att_db_attribute_group_type_add(UUID16_PRIMARY_SERVICE);
    att_db_attribute_group_type_add(UUID16_SECONDARY_SERVICE);
    att_db_attribute_group_type_add(UUID16_CHARACTERISTIC);

    gatt_permary_service_define(UUID16_GENERIC_ATTRIBUTE_SERVICE);
    access.access_mode = ATT_ACCESS_MODE_BY_CB;
    access.u.by_cb.cb = gatt_service_changed_access_cb;
    access.u.by_cb.original_param = NULL;
    descriptors_param->value_addr = (uint8_t *)&sevice_change_ccc;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_INDICATE
        , UUID16_SERVICE_CHANGED, &access
        , ATT_PERMISSIONS_INDICATION
        , GATT_DESCRIPTOR_TYPE_CLIENT_CHARACTERISTIC_CONFIGURATION, &descriptors_param[0]);
    access.access_mode = ATT_ACCESS_MODE_BY_CB;
    access.u.by_cb.cb = gatt_client_supported_features_access_cb;
    access.u.by_cb.original_param = NULL;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ | GATT_CHARACTERISTIC_PROPERTIES_WRITE
        , UUID16_CLIENT_SUPPORTED_FEATURES, &access
        , ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
    access.access_mode = ATT_ACCESS_MODE_BY_CB;
    access.u.by_cb.cb = gatt_database_hash_access_cb;
    access.u.by_cb.original_param = NULL;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_DATABASE_HASH, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
    access.access_mode = ATT_ACCESS_MODE_BY_ADDR;
    access.u.by_addr.len = sizeof(server_supported_features);
    access.u.by_addr.addr = (uint8_t *)&server_supported_features;
    gatt_characteristic_definition(
        GATT_CHARACTERISTIC_PROPERTIES_READ
        , UUID16_SERVER_SUPPORTED_FEATURES, &access
        , ATT_PERMISSIONS_READABLE
        , GATT_DESCRIPTOR_TYPE_NULL, NULL);
}


void gatt_init(void)
{
    DBG_IPRINTF("gatt_init start\n");
    att_init();
    gatt_service_add();
}