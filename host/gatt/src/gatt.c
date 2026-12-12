#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gatt_internal.h"

uint16_t gatt_primary_service_define(gatt_service_definition_value_t *definition_value)
{
    return att_attribute_add(UUID16_PRIMARY_SERVICE, ATT_PERMISSIONS_READABLE, sizeof(gatt_service_definition_value_t), (uint8_t *)definition_value, false, NULL, NULL);
}

uint16_t gatt_include_define(gatt_include_definition_value_t *definition_value)
{
    return att_attribute_add(UUID16_PRIMARY_SERVICE, ATT_PERMISSIONS_READABLE, sizeof(gatt_include_definition_value_t), (uint8_t *)definition_value, false, NULL, NULL);
}

uint16_t gatt_characteristic_definition(gatt_characteristic_declaration_value_t *declaration_value, uint8_t *characteristic_value, uint16_t characteristic_value_len, uint8_t characteristic_variable
    , uint8_t characteristic_value_permissions, gatt_characteristic_value_updated_cb_t updated_cb, void *original_param, uint8_t descriptors_types, gatt_characteristic_descriptor_param_t *descriptors_param)
{
    uint16_t characteristic_value_handle = 0;
    uint16_t cccd_handle = 0;

    // characteristic declaration
    att_attribute_add(UUID16_CHARACTERISTIC, ATT_PERMISSIONS_READABLE, sizeof(gatt_characteristic_declaration_value_t), (uint8_t *)declaration_value, false, NULL, NULL);
    // characteristic value
    characteristic_value_handle = att_attribute_add(declaration_value->Characteristic_UUID, characteristic_value_permissions, characteristic_value_len, characteristic_value, characteristic_variable, gatt_att_attribute_updated_cb, NULL);
    declaration_value->Characteristic_Value_Attribute_Handle = characteristic_value_handle;  // 设置characteristic_value_handle
    // characteristic descriptors
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_EXTENDED_PROPERTIES_MASK) {
        att_attribute_add(UUID16_CHARACTERISTIC_EXTENDED_PROPERTIES, ATT_PERMISSIONS_READABLE, sizeof(gatt_characteristic_extended_properties_value_t), descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_USER_DESCRIPTION_MASK) {
        att_attribute_add(UUID16_CHARACTERISTIC_USER_DESCRIPTION, descriptors_param->permissions, descriptors_param->len, descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CLIENT_CHARACTERISTIC_CONFIGURATION) {
        cccd_handle = att_attribute_add(UUID16_CLIENT_CHARACTERISTIC_CONFIGURATION, ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE | ATT_PERMISSIONS_AUTHENTICATION, sizeof(gatt_client_characteristic_configuration_value_t), descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_SERVER_CHARACTERISTIC_CONFIGURATION) {
        att_attribute_add(UUID16_SERVER_CHARACTERISTIC_CONFIGURATION, ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE | ATT_PERMISSIONS_AUTHENTICATION, sizeof(gatt_server_characteristic_configuration_value_t), descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_PRESENTATION_FORMAT) {
        att_attribute_add(UUID16_CHARACTERISTIC_PRESENTATION_FORMAT, ATT_PERMISSIONS_READABLE, sizeof(gatt_characteristic_presentation_format_value_t), descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_AGGREGATE_FORMAT) {
        att_attribute_add(UUID16_CHARACTERISTIC_AGGREGATE_FORMAT, ATT_PERMISSIONS_READABLE, descriptors_param->len, descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }

    if(cccd_handle) {
        gatt_cccd_information_add(characteristic_value_handle, cccd_handle);
    }

    if(updated_cb) {
        gatt_key_characteristic_add(characteristic_value_handle, updated_cb, original_param);
    }
    return characteristic_value_handle;
}

void gatt_connection_resource_add(gatt_connection_resource_t *resource, gap_handle_t gap_handle)
{
    memset(resource, 0, sizeof(gatt_connection_resource_t));
    resource->gap_handle = gap_handle;
    att_connection_resource_add(&resource->att_connection_resource, gap_handle);
    add_node_to_tail(&gatt_context.resource_list, (node_t *)resource);
}

void gatt_req(gatt_req_t *req)
{
    uint8_t param_valid = true;
    gatt_connection_resource_t *resource = NULL;

    // TODO: 检查参数
    resource = gatt_connection_resource_get(req->param.gap_handle);
    if(!resource) {
        param_valid = false;
    }
    else {
        if(req->id == GATT_REQ_LOCAL_ATTRIBUTE_UPDATE) {

        }
        else if(req->id == GATT_REQ_REMOTE_ATTRIBUTE_READ) {

        }
        else if(req->id == GATT_REQ_REMOTE_ATTRIBUTE_WRITE) {

        }
    }
    if(param_valid) {
        add_node_to_tail(&resource->req_list, (node_t *)req);
        gatt_try_to_process_next_req(resource);
    }
    else {
        DBG_WPRINTF("Invalid parameter!!!\n");
    }
}


void gatt_service_add(void)
{
    gatt_characteristic_descriptor_param_t descriptors_param[1];

    // add att group type
    att_attribute_group_type_add(UUID16_PRIMARY_SERVICE);
    att_attribute_group_type_add(UUID16_SECONDARY_SERVICE);
    att_attribute_group_type_add(UUID16_CHARACTERISTIC);
    gatt_context.server_definition.Service_UUID = UUID16_GENERIC_ATTRIBUTE_SERVICE;
    gatt_primary_service_define(&gatt_context.server_definition);
    // Service Changed declaration
    gatt_context.service_changed_declaration.Characteristic_Properties = GATT_CHARACTERISTIC_PROPERTIES_INDICATE;
    gatt_context.service_changed_declaration.Characteristic_UUID = UUID16_SERVICE_CHANGED;
    descriptors_param[0].value_addr = (uint8_t *)&gatt_context.sevice_change_ccc;
    descriptors_param[0].len = sizeof(gatt_context.sevice_change_ccc);
    gatt_context.service_changed_handle = gatt_characteristic_definition(
        &gatt_context.service_changed_declaration,
        (uint8_t *)&gatt_context.service_changed,
        sizeof(gatt_context.service_changed), false,
        ATT_PERMISSIONS_INDICATION,
        gatt_gatt_characteristic_value_updated_cb, NULL,
        GATT_DESCRIPTOR_TYPE_CLIENT_CHARACTERISTIC_CONFIGURATION, descriptors_param
    );
    // Client Supported Features declaration
    gatt_context.client_supported_features_declaration.Characteristic_Properties = GATT_CHARACTERISTIC_PROPERTIES_READ | GATT_CHARACTERISTIC_PROPERTIES_WRITE;
    gatt_context.client_supported_features_declaration.Characteristic_UUID = UUID16_CLIENT_SUPPORTED_FEATURES;
    gatt_characteristic_definition(
        &gatt_context.client_supported_features_declaration,
        (uint8_t *)&gatt_context.client_supported_features,
        sizeof(gatt_context.client_supported_features), true,
        ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE,
        gatt_gatt_characteristic_value_updated_cb, NULL,
        GATT_DESCRIPTOR_TYPE_NULL, NULL
    );
    // Database Hash declaration
    // gatt_context.database_hash_declaration.Characteristic_Properties = GATT_CHARACTERISTIC_PROPERTIES_READ;
    // gatt_context.database_hash_declaration.Characteristic_UUID = UUID16_DATABASE_HASH;
    // gatt_characteristic_definition(
    //     &gatt_context.database_hash_declaration,
    //     (uint8_t *)&gatt_context.database_hash,
    //     sizeof(gatt_context.database_hash), false,
    //     ATT_PERMISSIONS_READABLE,
    //     NULL, NULL,
    //     GATT_DESCRIPTOR_TYPE_NULL, NULL
    // );
    // Server Supported Features declaration
    gatt_context.server_supported_features_declaration.Characteristic_Properties = GATT_CHARACTERISTIC_PROPERTIES_READ;
    gatt_context.server_supported_features_declaration.Characteristic_UUID = UUID16_SERVER_SUPPORTED_FEATURES;
    gatt_characteristic_definition(
        &gatt_context.server_supported_features_declaration,
        (uint8_t *)&gatt_context.server_supported_features,
        sizeof(gatt_context.server_supported_features), false,
        ATT_PERMISSIONS_READABLE,
        NULL, NULL,
        GATT_DESCRIPTOR_TYPE_NULL, NULL
    );
}

void gatt_evt_handler_register(gatt_evt_handler_node_t *handler_node)
{
    add_node_to_tail(&gatt_context.evt_handler_list, (node_t *)handler_node);
}

void gatt_evt_handler_unregister(gatt_evt_handler_node_t *handler_node)
{
    remove_node_form_list(&gatt_context.evt_handler_list, (node_t *)handler_node);
}

void gatt_init(void)
{
    gatt_context.att_evt_handler.handle = gatt_att_evt_handle;
    gatt_context.att_evt_handler.original_param = NULL;
    att_evt_handler_register(&gatt_context.att_evt_handler);
    gatt_context.sm_evt_handler.handle = gatt_sm_evt_handle;
    gatt_context.sm_evt_handler.original_param = NULL;
    sm_evt_handler_register(&gatt_context.sm_evt_handler);
    gatt_service_add();
}