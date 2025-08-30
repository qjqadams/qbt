#ifndef _GATT_INTERNAL_H_
#define _GATT_INTERNAL_H_

#include "assigned_numbers.h"
#include "att_ui.h"
#include "sm_ui.h"
#include "gatt_common.h"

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

#define GATT_KEY_CHARACTERISTIC_MAX_NUM  (16)


typedef struct gatt_cccd_information_s {
    uint16_t cccd_handle;
    uint16_t characteristic_value_handle;
    uint8_t characteristic_updated;
} gatt_cccd_information_t;

typedef struct gatt_key_characteristic_s {
    uint16_t characteristic_value_handle;
    void *original_param;
    gatt_characteristic_value_updated_cb_t updated_cb;
} gatt_key_characteristic_t;

typedef struct gatt_context_s {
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

    gatt_cccd_information_t cccd_information[GATT_CCCD_INFORMATION_MAX_NUM];
    uint16_t cccd_information_num;
    gatt_key_characteristic_t key_characteristic[GATT_KEY_CHARACTERISTIC_MAX_NUM];
    uint8_t key_characteristic_num;
    node_t *resource_list;
    node_t *evt_handler_list;
    gatt_evt_param_t evt_param;
    att_evt_handler_node_t att_evt_handler;
    sm_evt_handler_node_t sm_evt_handler;
} gatt_context_t;

extern gatt_context_t gatt_context;

void gatt_service_add(void);
void gatt_att_evt_handle(att_evt_id_t evt_id, att_evt_param_t *evt_param, void *original_param);
void gatt_sm_evt_handle(sm_evt_id_t evt_id, sm_evt_param_t *evt_param, void *original_param);
void gatt_att_attribute_updated_cb(gap_handle_t gap_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len, void *original_param, uint8_t by_local);
void gatt_cccd_information_add(uint16_t characteristic_value_handle, uint16_t cccd_handle);
void gatt_key_characteristic_add(uint16_t characteristic_value_handle, gatt_characteristic_value_updated_cb_t updated_cb, void *original_param);
gatt_connection_resource_t *gatt_connection_resource_get(gap_handle_t gap_handle);
void gatt_try_to_process_next_req(gatt_connection_resource_t *resource);
void gatt_gatt_characteristic_value_updated_cb(gap_handle_t gap_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len, void *original_param, uint8_t by_local);
void gatt_call_evt_handler(gatt_evt_id_t evt_id, gatt_evt_param_t *evt_param);

#endif  // _GATT_INTERNAL_H_