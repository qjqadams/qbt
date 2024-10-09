#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "gatt_internal.h"

static void gatt_server_try_to_handle_key_characteristic(gatt_server_context_t *context);

static uint8_t gatt_server_handle_alloc(gatt_server_context_t *context, uint8_t *gatt_server_handle)
{
    uint8_t i = 0;

    if(context && gatt_server_handle) {
        for(i = 0; i < GATT_SERVER_MAX_NUM; i++) {
            if(gatt_context.server_contexts[i] == context) {
                DBG_EPRINTF("context=0x%x already created!!!\n", context);
                return false;
            }
        }
        for(i = 0; i < GATT_SERVER_MAX_NUM; i++) {
            if(!gatt_context.server_contexts[i]) {
                gatt_context.server_contexts[i] = context;
                gatt_server_handle[0] = i;
                return true;
            }
        }
    }
    DBG_EPRINTF("att_handle_alloc failed!!! context=0x%x\n", context);
    return false;
}

#if 0
static void gatt_server_handle_free(uint8_t gatt_server_handle)
{
    if((gatt_server_handle < GATT_SERVER_MAX_NUM) && (gatt_context.server_contexts[i])) {
        gatt_context.server_contexts[i] = NULL;
    }
    else {
        DBG_EPRINTF("gatt_server_handle=0x%x GATT_SERVER_MAX_NUM=0x%x gatt_server_context=0x%x\n", gatt_server_handle, GATT_SERVER_MAX_NUM, gatt_context.server_contexts[i]);
    }
}
#endif

gatt_server_context_t *gatt_server_context_get(uint8_t gatt_server_handle)
{
    if((gatt_server_handle < GATT_SERVER_MAX_NUM) && gatt_context.server_contexts[gatt_server_handle]) {
        return gatt_context.server_contexts[gatt_server_handle];
    }
    DBG_EPRINTF("gatt_server_handle=0x%x does not exist!!!\n", gatt_server_handle);
    return NULL;
}

gatt_server_context_t *gatt_server_context_get_by_key_characteristic(gatt_server_key_characteristic_t *characteristic)
{
    uint8_t i = 0;

    for(i = 0; i < GATT_SERVER_MAX_NUM; i++) {
        if(gatt_context.server_contexts[i] && (characteristic >= gatt_context.server_contexts[i]->characteristics) && (characteristic <= &gatt_context.server_contexts[i]->characteristics[GATT_SERVER_KEY_CHARACTERISTIC_MAX_NUM])) {
            return gatt_context.server_contexts[i];
        }
    }
    DBG_EPRINTF("characteristic=0x%x does not exist!!!\n", characteristic);
    return NULL;
}

static void gatt_att_msg_server_indication_cb(void *cb_param, att_msg_result_t *result)
{
    gatt_server_context_t *context = cb_param;

    if(result->server_indication.status == ATT_MSG_STATUS_SUCCEEDED) {
        if(context->characteristic_in_handle->cb) {
            // 处理完成
            uint8_t *characteristic_value = NULL;
            uint16_t characteristic_value_len = 0;
            att_db_attribute_value_info_get(context->att_context_handle, context->characteristic_in_handle->characteristic_value_handle, &characteristic_value_len, &characteristic_value);
            context->characteristic_in_handle->written = false;
            context->characteristic_in_handle->cb(characteristic_value, characteristic_value_len, context->characteristic_in_handle->param);
            context->characteristic_in_handle = NULL;
            gatt_server_try_to_handle_key_characteristic(context);
        }
        else {
            // 处理完成
            context->characteristic_in_handle->written = false;
            context->characteristic_in_handle = NULL;
            gatt_server_try_to_handle_key_characteristic(context);
        }
    }
}

static void gatt_att_msg_server_notification_cb(void *cb_param, att_msg_result_t *result)
{
    gatt_server_context_t *context = cb_param;
    gatt_client_characteristic_configuration_value_t *cccd = NULL;

    if(result->server_notification.status == ATT_MSG_STATUS_SUCCEEDED) {
        att_db_attribute_value_info_get(context->att_context_handle, context->characteristic_in_handle->cccd_handle, NULL, (uint8_t **)&cccd);
        if(cccd->Indication) {
            context->att_msg.id = ATT_MSG_SERVER_INDICATION;
            context->att_msg.param.server_indication.Attribute_Handle = context->characteristic_in_handle->characteristic_value_handle;
            context->att_msg.cb = gatt_att_msg_server_indication_cb;
            context->att_msg.cb_param = context;
            att_msg_push(context->att_context_handle, &context->att_msg);
        }
        else if(context->characteristic_in_handle->cb) {
            // 处理完成
            uint8_t *characteristic_value = NULL;
            uint16_t characteristic_value_len = 0;
            att_db_attribute_value_info_get(context->att_context_handle, context->characteristic_in_handle->characteristic_value_handle, &characteristic_value_len, &characteristic_value);
            context->characteristic_in_handle->written = false;
            context->characteristic_in_handle->cb(characteristic_value, characteristic_value_len, context->characteristic_in_handle->param);
            context->characteristic_in_handle = NULL;
            gatt_server_try_to_handle_key_characteristic(context);
        }
        else {
            // 处理完成
            context->characteristic_in_handle->written = false;
            context->characteristic_in_handle = NULL;
            gatt_server_try_to_handle_key_characteristic(context);
        }
    }
}

static void gatt_async_call_characteristics_cb(void **params)
{
    gatt_server_context_t *context = params[0];
    uint8_t *characteristic_value = NULL;
    uint16_t characteristic_value_len = 0;

    DBG_IPRINTF("gatt_async_call_characteristics_cb\n");
    att_db_attribute_value_info_get(context->att_context_handle, context->characteristic_in_handle->characteristic_value_handle, &characteristic_value_len, &characteristic_value);
    context->characteristic_in_handle->written = false;
    context->characteristic_in_handle->cb(characteristic_value, characteristic_value_len, context->characteristic_in_handle->param);
    context->characteristic_in_handle = NULL;
    gatt_server_try_to_handle_key_characteristic(context);
}

static void gatt_server_try_to_handle_key_characteristic(gatt_server_context_t *context)
{
    gatt_client_characteristic_configuration_value_t *cccd = NULL;
    uint8_t i = 0;

    if(!context->characteristic_in_handle) {
        for(i = 0; i < context->characteristics_num; i++) {
            DBG_IPRINTF("try_to_handle: characteristic_value_handle=0x%x cccd_handle=0x%x written=0x%x\n", context->characteristics[i].characteristic_value_handle, context->characteristics[i].cccd_handle, context->characteristics[i].written);
            if(context->characteristics[i].written) {
                context->characteristic_in_handle = &context->characteristics[i];
                if(context->characteristics[i].cccd_handle) {
                    att_db_attribute_value_info_get(context->att_context_handle, context->characteristics[i].cccd_handle, NULL, (uint8_t **)&cccd);
                    DBG_IPRINTF("Indication=0x%x\n", cccd->Indication);
                    if(cccd->Notification) {
                        // TODO: att Notification
                        context->att_msg.id = ATT_MSG_SERVER_NOTIFICATION;
                        context->att_msg.param.server_notification.Attribute_Handle = context->characteristics[i].characteristic_value_handle;
                        context->att_msg.cb = gatt_att_msg_server_notification_cb;
                        context->att_msg.cb_param = context;
                        att_msg_push(context->att_context_handle, &context->att_msg);
                        break;
                    }
                    else if(cccd->Indication) {
                        context->att_msg.id = ATT_MSG_SERVER_INDICATION;
                        context->att_msg.param.server_indication.Attribute_Handle = context->characteristics[i].characteristic_value_handle;
                        context->att_msg.cb = gatt_att_msg_server_indication_cb;
                        context->att_msg.cb_param = context;
                        att_msg_push(context->att_context_handle, &context->att_msg);
                        break;
                    }
                }
                if(context->characteristics[i].cb) {
                    port_async_call_func(gatt_async_call_characteristics_cb, 1, (void **)&context);
                    break;
                }
                else {
                    // 无需处理，查看下一个characteristic
                    context->characteristics[i].written = false;
                    context->characteristic_in_handle = NULL;
                }
            }
        }
    }
}

static void gatt_server_attribute_written_cb(uint16_t Attribute_Handle, void *param)
{
    gatt_server_context_t *context = param;
    uint8_t i = 0;
    
    DBG_IPRINTF("gatt_server_attribute_written_cb: Attribute_Handle=0x%x\r\n", Attribute_Handle);
    // 是否是key characteristic被写
    for(i = 0; i < context->characteristics_num; i++) {
        DBG_IPRINTF("characteristic_value_handle=0x%x Attribute_Handle=0x%x\n", context->characteristics[i].characteristic_value_handle, Attribute_Handle);
        if(context->characteristics[i].characteristic_value_handle == Attribute_Handle) {
            context->characteristics[i].written = true;  // 记下characteristics已被写
            gatt_server_try_to_handle_key_characteristic(context);
            return;
        }
    }
}

static void gatt_server_key_characteristic_add(gatt_server_context_t *context, uint16_t characteristic_value_handle, uint16_t cccd_handle, gatt_server_characteristic_value_written_cb_t cb, void *param)
{
    if(context->characteristics_num < GATT_SERVER_KEY_CHARACTERISTIC_MAX_NUM) {
        context->characteristics[context->characteristics_num].characteristic_value_handle = characteristic_value_handle;
        context->characteristics[context->characteristics_num].cccd_handle = cccd_handle;
        context->characteristics[context->characteristics_num].cb = cb;
        context->characteristics[context->characteristics_num].param = param;
        context->characteristics_num++;
    }
    else {
        DBG_EPRINTF("failed! characteristics_num=0x%x >= GATT_SERVER_KEY_CHARACTERISTIC_MAX_NUM=0x%x\r\n", context->characteristics_num, GATT_SERVER_KEY_CHARACTERISTIC_MAX_NUM);
    }
}

uint16_t gatt_permary_service_define(uint8_t gatt_server_handle, gatt_service_definition_value_t *definition_value)
{
    gatt_server_context_t *context = NULL;

    context = gatt_server_context_get(gatt_server_handle);
    return att_db_attribute_add(context->att_context_handle, UUID16_PRIMARY_SERVICE, ATT_PERMISSIONS_READABLE, sizeof(gatt_service_definition_value_t), (uint8_t *)definition_value, false, NULL, NULL);
}

uint16_t gatt_include_define(uint8_t gatt_server_handle, gatt_include_definition_value_t *definition_value)
{
    gatt_server_context_t *context = NULL;

    context = gatt_server_context_get(gatt_server_handle);
    return att_db_attribute_add(context->att_context_handle, UUID16_PRIMARY_SERVICE, ATT_PERMISSIONS_READABLE, sizeof(gatt_include_definition_value_t), (uint8_t *)definition_value, false, NULL, NULL);
}

uint16_t gatt_characteristic_definition(uint8_t gatt_server_handle, gatt_characteristic_declaration_value_t *declaration_value, uint8_t *characteristic_value, uint16_t characteristic_value_len, uint8_t characteristic_variable
    , uint8_t characteristic_value_permissions, gatt_server_characteristic_value_written_cb_t written_cb, void *cb_param, uint8_t descriptors_types, gatt_characteristic_descriptor_param_t *descriptors_param)
{
    gatt_server_context_t *context = NULL;
    uint16_t characteristic_value_handle = 0;
    uint16_t cccd_handle = 0;

    context = gatt_server_context_get(gatt_server_handle);
    // characteristic declaration
    att_db_attribute_add(context->att_context_handle, UUID16_CHARACTERISTIC, ATT_PERMISSIONS_READABLE, sizeof(gatt_characteristic_declaration_value_t), (uint8_t *)declaration_value, false, NULL, NULL);
    // characteristic value
    characteristic_value_handle = att_db_attribute_add(context->att_context_handle, declaration_value->Characteristic_UUID, characteristic_value_permissions, characteristic_value_len, characteristic_value, characteristic_variable, gatt_server_attribute_written_cb, context);
    declaration_value->Characteristic_Value_Attribute_Handle = characteristic_value_handle;  // 设置characteristic_value_handle
    // characteristic descriptors
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_EXTENDED_PROPERTIES_MASK) {
        att_db_attribute_add(context->att_context_handle, UUID16_CHARACTERISTIC_EXTENDED_PROPERTIES, ATT_PERMISSIONS_READABLE, sizeof(gatt_characteristic_extended_properties_value_t), descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_USER_DESCRIPTION_MASK) {
        att_db_attribute_add(context->att_context_handle, UUID16_CHARACTERISTIC_USER_DESCRIPTION, descriptors_param->permissions, descriptors_param->len, descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CLIENT_CHARACTERISTIC_CONFIGURATION) {
        cccd_handle = att_db_attribute_add(context->att_context_handle, UUID16_CLIENT_CHARACTERISTIC_CONFIGURATION, ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE | ATT_PERMISSIONS_AUTHENTICATION, sizeof(gatt_client_characteristic_configuration_value_t), descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_SERVER_CHARACTERISTIC_CONFIGURATION) {
        att_db_attribute_add(context->att_context_handle, UUID16_SERVER_CHARACTERISTIC_CONFIGURATION, ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE | ATT_PERMISSIONS_AUTHENTICATION, sizeof(gatt_server_characteristic_configuration_value_t), descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_PRESENTATION_FORMAT) {
        att_db_attribute_add(context->att_context_handle, UUID16_CHARACTERISTIC_PRESENTATION_FORMAT, ATT_PERMISSIONS_READABLE, sizeof(gatt_characteristic_presentation_format_value_t), descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(descriptors_types & GATT_DESCRIPTOR_TYPE_CHARACTERISTIC_AGGREGATE_FORMAT) {
        att_db_attribute_add(context->att_context_handle, UUID16_CHARACTERISTIC_AGGREGATE_FORMAT, ATT_PERMISSIONS_READABLE, descriptors_param->len, descriptors_param->value_addr, false, NULL, NULL);
        descriptors_param++;
    }
    if(written_cb || cccd_handle) {
        gatt_server_key_characteristic_add(context, characteristic_value_handle, cccd_handle, written_cb, cb_param);
    }
    return characteristic_value_handle;
}

void gatt_server_change(void *param)
{
    gatt_server_context_t *context = param;
    
    DBG_IPRINTF("gatt_server_change characteristic_in_handle=0x%x\n", context->characteristic_in_handle);
    context->service_changed.start_of_range = 1;
    context->service_changed.end_of_range = 10;
    att_db_attribute_value_update(context->att_context_handle, context->service_changed_handle, (uint8_t *)&context->service_changed, sizeof(context->service_changed));
}

void gatt_server_change_written_cb(uint8_t *value, uint8_t value_len, void *param)
{
    DBG_IPRINTF("gatt_server_change_written_cb\r\n");
    port_add_timer(2000, gatt_server_change, param);
}

static void gatt_server_client_supported_features_written_cb(uint8_t *value, uint8_t value_len, void *param)
{
    DBG_IPRINTF("client_supported_features_written\r\n");
}

static void gatt_service_add(uint8_t gatt_server_handle)
{
    gatt_server_context_t *context = NULL;
    gatt_characteristic_descriptor_param_t descriptors_param[1];

    context = gatt_server_context_get(gatt_server_handle);
    // add att group type
    att_db_attribute_group_type_add(context->att_context_handle, UUID16_PRIMARY_SERVICE);
    att_db_attribute_group_type_add(context->att_context_handle, UUID16_SECONDARY_SERVICE);
    att_db_attribute_group_type_add(context->att_context_handle, UUID16_CHARACTERISTIC);

    context->server_definition.Service_UUID = UUID16_GENERIC_ATTRIBUTE_SERVICE;
    gatt_permary_service_define(gatt_server_handle, &context->server_definition);
    // Service Changed declaration
    context->service_changed_declaration.Characteristic_Properties = GATT_CHARACTERISTIC_PROPERTIES_INDICATE;
    context->service_changed_declaration.Characteristic_UUID = UUID16_SERVICE_CHANGED;
    descriptors_param[0].value_addr = (uint8_t *)&context->sevice_change_ccc;
    descriptors_param[0].len = sizeof(context->sevice_change_ccc);
    context->service_changed_handle = gatt_characteristic_definition(
        gatt_server_handle,
        &context->service_changed_declaration,
        (uint8_t *)&context->service_changed,
        sizeof(context->service_changed), false,
        ATT_PERMISSIONS_INDICATION,
        gatt_server_change_written_cb, context,
        GATT_DESCRIPTOR_TYPE_CLIENT_CHARACTERISTIC_CONFIGURATION, descriptors_param
    );
    // Client Supported Features declaration
    context->client_supported_features_declaration.Characteristic_Properties = GATT_CHARACTERISTIC_PROPERTIES_READ | GATT_CHARACTERISTIC_PROPERTIES_WRITE;
    context->client_supported_features_declaration.Characteristic_UUID = UUID16_CLIENT_SUPPORTED_FEATURES;
    gatt_characteristic_definition(
        gatt_server_handle,
        &context->client_supported_features_declaration,
        (uint8_t *)&context->client_supported_features,
        sizeof(context->client_supported_features), true,
        ATT_PERMISSIONS_READABLE | ATT_PERMISSIONS_WRITEABLE,
        gatt_server_client_supported_features_written_cb, context,
        GATT_DESCRIPTOR_TYPE_NULL, NULL
    );
    // Database Hash declaration
    context->database_hash_declaration.Characteristic_Properties = GATT_CHARACTERISTIC_PROPERTIES_READ;
    context->database_hash_declaration.Characteristic_UUID = UUID16_DATABASE_HASH;
    gatt_characteristic_definition(
        gatt_server_handle,
        &context->database_hash_declaration,
        (uint8_t *)&context->database_hash,
        sizeof(context->database_hash), false,
        ATT_PERMISSIONS_READABLE,
        NULL, NULL,
        GATT_DESCRIPTOR_TYPE_NULL, NULL
    );
    // Server Supported Features declaration
    context->server_supported_features_declaration.Characteristic_Properties = GATT_CHARACTERISTIC_PROPERTIES_READ;
    context->server_supported_features_declaration.Characteristic_UUID = UUID16_SERVER_SUPPORTED_FEATURES;
    gatt_characteristic_definition(
        gatt_server_handle,
        &context->server_supported_features_declaration,
        (uint8_t *)&context->server_supported_features,
        sizeof(context->server_supported_features), false,
        ATT_PERMISSIONS_READABLE,
        NULL, NULL,
        GATT_DESCRIPTOR_TYPE_NULL, NULL
    );
    port_add_timer(2000, gatt_server_change, context);
}

void gatt_server_alloc(uint8_t *gatt_server_handle, gatt_server_context_t *context)
{
    if(gatt_server_handle_alloc(context, gatt_server_handle)) {
        return;
    }
    DBG_EPRINTF("context=0x%x alloc failed!!!\n", context);
}

static void gatt_gap_events_handle(gap_event_id_t event_id, void *event_param, void *original_param)
{
    gatt_server_context_t *context = original_param;

    if(event_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        // TODO:是否绑定，若绑定则恢复CCCD
    }
    else if(event_id == GAP_EVT_PERIPHERAL_DISCONNECTED) {
        gatt_client_characteristic_configuration_value_t *cccd = NULL;
        uint8_t i = 0;
        // 清除CCCD
        for(i = 0; i < context->characteristics_num; i++) {
            if(context->characteristics[i].cccd_handle) {
                att_db_attribute_value_info_get(context->att_context_handle, context->characteristics[i].cccd_handle, NULL, (uint8_t **)&cccd);
                cccd->Notification = 0;
                cccd->Indication = 0;
            }
        }
    }
}

void gatt_server_init(uint8_t gatt_server_handle, uint8_t att_context_handle, uint8_t gap_role_handle)
{
    gatt_server_context_t *context = NULL;
    
    context = gatt_server_context_get(gatt_server_handle);
    memset(context, 0, sizeof(gatt_server_context_t));
    context->characteristics_num = 0;
    context->att_context_handle = att_context_handle;
    context->gap_role_handle = gap_role_handle;
    context->gap_events_handler_node.original_param = context;
    context->gap_events_handler_node.handle = gatt_gap_events_handle;
    gap_events_handler_register(&context->gap_events_handler_node);
    gatt_service_add(gatt_server_handle);
}

void gatt_server_characteristic_update(uint8_t gatt_server_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len)
{
    gatt_server_context_t *context = NULL;
    
    context = gatt_server_context_get(gatt_server_handle);
    att_db_attribute_value_update(context->att_context_handle, Attribute_Handle, value, value_len);
}