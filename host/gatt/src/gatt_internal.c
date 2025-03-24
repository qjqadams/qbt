#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gatt_internal.h"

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

gatt_context_t gatt_context = {0};

void gatt_try_to_process_next_characteristic_updated(gatt_connection_resource_t *resource);

void gatt_gatt_characteristic_value_updated_cb(gap_handle_t gap_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len, void *original_param, uint8_t by_local)
{

}

gatt_connection_resource_t *gatt_connection_resource_get(gap_handle_t gap_handle)
{
    gatt_connection_resource_t *resource = (gatt_connection_resource_t *)gatt_context.resource_list;

    while(resource) {
        if(resource->gap_handle == gap_handle) {
            return resource;
        }
        resource = (gatt_connection_resource_t *)resource->next;
    }
    return NULL;
}

void gatt_client_att_req_cb(void *original_param, att_req_result_t *result)
{
    att_pdu_t *att_pdu = NULL;
    uint16_t pdu_len = 0;

    if(result->status == ATT_REQ_STATUS_SUCCEEDED) {
        if(result->id == ATT_REQ_READ_BY_GROUP_TYPE_REQ) {
            att_pdu = result->param.read_by_group_type_req.att_pdu;
            pdu_len = result->param.read_by_group_type_req.pdu_len;
            if(att_pdu->parameters.read_by_group_type_rsp.Length == 2 + 2 + sizeof(uuid16_t)) {
                for(uint8_t i=0; (i+1)*att_pdu->parameters.read_by_group_type_rsp.Length<(pdu_len-2); i++) {
                    DBG_IPRINTF("Serivce: 0x%x 0x%x~0x%x\n"
                        , *(uuid16_t *)att_pdu->parameters.read_by_group_type_rsp.tuple[i].Attribute_Value
                        , att_pdu->parameters.read_by_group_type_rsp.tuple[i].Attribute_Handle
                        , att_pdu->parameters.read_by_group_type_rsp.tuple[i].End_Group_Handle);
                }
            }
            else if(att_pdu->parameters.read_by_group_type_rsp.Length == 2 + 2 + sizeof(uuid128_t)) {

            }
        }
        // else if() {

        // }
    }
    else {
        DBG_EPRINTF("att_req failed!!! id=0x%x\n", result->id);
    }
}

void gatt_att_evt_handle(att_evt_id_t evt_id, att_evt_param_t *evt_param, void *original_param)
{
    if(evt_id == ATT_EVT_OPENED) {
        gatt_connection_resource_t *resource = NULL;
        resource = gatt_connection_resource_get(evt_param->opened.gap_handle);
        // 开始搜索所有Service和Characteristic
        resource->client_att_req.id = ATT_REQ_READ_BY_GROUP_TYPE_REQ;
        resource->client_att_req.param.read_by_group_type_req.gap_handle = evt_param->opened.gap_handle;
        resource->client_att_req.param.read_by_group_type_req.Starting_Handle = ATT_ATTRIBUTE_HANDLE_MIN;
        resource->client_att_req.param.read_by_group_type_req.Ending_Handle = ATT_ATTRIBUTE_HANDLE_MAX;
        resource->client_att_req.param.read_by_group_type_req.Attribute_Group_Type = UUID16_PRIMARY_SERVICE;
        resource->client_att_req.cb = gatt_client_att_req_cb;
        resource->client_att_req.original_param = resource;
        att_req(&resource->client_att_req);
    }
}

void gatt_cccd_information_add(uint16_t characteristic_value_handle, uint16_t cccd_handle)
{
    gatt_context.cccd_information[gatt_context.cccd_information_num].characteristic_value_handle = characteristic_value_handle;
    gatt_context.cccd_information[gatt_context.cccd_information_num].cccd_handle = cccd_handle;
    gatt_context.cccd_information_num++;
}

gatt_cccd_information_t *gatt_cccd_information_get_by_characteristic_value_handle(gap_handle_t gap_handle, uint16_t characteristic_value_handle)
{
    uint8_t i = 0;

    for(i=0; i<gatt_context.cccd_information_num; i++) {
        if(gatt_context.cccd_information[i].characteristic_value_handle == characteristic_value_handle) {
            return &gatt_context.cccd_information[i];
        }
    }
    return NULL;
}

gatt_cccd_information_t *gatt_cccd_information_get_by_cccd_handle(gap_handle_t gap_handle, uint16_t cccd_handle)
{
    uint8_t i = 0;

    for(i=0; i<gatt_context.cccd_information_num; i++) {
        if(gatt_context.cccd_information[i].cccd_handle == cccd_handle) {
            return &gatt_context.cccd_information[i];
        }
    }
    return NULL;
}

// void gatt_att_cccd_updated_cb(gap_handle_t gap_handle, uint16_t Attribute_Handle, uint8_t value, uint8_t value_len, void *param, uint8_t by_local)
// {
//     gatt_connection_resource_t *resource = NULL;
//     uint8_t i = 0;

//     resource = gatt_connection_resource_get(gap_handle);
//     for(; i<resource->cccd_information_num; i++) {
//         if(resource->cccd_information[i].cccd_handle == Attribute_Handle) {
//             resource->cccd_information[i].cccd_value = value[0];
//         }
//     }
// }

void gatt_server_att_req_cb(void *original_param, att_req_result_t *result)
{
    gatt_connection_resource_t *resource = original_param;
    uint8_t *cccd_value_in_process = resource->cccd_value_in_process;

    if(result->status == ATT_REQ_STATUS_SUCCEEDED) {
        if(result->id == ATT_REQ_HANDLE_VALUE_IND) {
            if(cccd_value_in_process[0] & GATT_CCCD_NOTIFICATION_MASK) {
                resource->server_att_req.id = ATT_REQ_HANDLE_VALUE_NTF;
                resource->server_att_req.param.handle_value_ntf.gap_handle = resource->gap_handle;
                resource->server_att_req.param.handle_value_ntf.Attribute_Handle = gatt_context.cccd_information[resource->cccd_value_index_in_process].characteristic_value_handle;
                resource->server_att_req.cb = gatt_server_att_req_cb;
                resource->server_att_req.original_param = resource;
                att_req(&resource->server_att_req);
            }
            else {
                resource->cccd_value_in_process = NULL;
                gatt_try_to_process_next_characteristic_updated(resource);
            }
        }
        else if(result->id == ATT_REQ_HANDLE_VALUE_NTF) {
            resource->cccd_value_in_process = NULL;
            gatt_try_to_process_next_characteristic_updated(resource);
        }
    }
    else {
        DBG_EPRINTF("att_req failed!!! id=0x%x\n", result->id);
    }
}

void gatt_try_to_process_next_characteristic_updated(gatt_connection_resource_t *resource)
{
    uint16_t i = 0;

    if(!resource->cccd_value_in_process) {
        for(i=0; i<gatt_context.cccd_information_num; i++) {
            if(gatt_context.cccd_information[i].characteristic_updated) {
                // INDICATION和NOTIFICATION都使能，则先INDICATION再NOTIFICATION
                if(resource->cccd_value[i] & GATT_CCCD_INDICATION_MASK) {
                    resource->cccd_value_in_process = &resource->cccd_value[i];
                    resource->cccd_value_index_in_process = i;
                    resource->server_att_req.id = ATT_REQ_HANDLE_VALUE_IND;
                    resource->server_att_req.param.handle_value_ind.gap_handle = resource->gap_handle;
                    resource->server_att_req.param.handle_value_ind.Attribute_Handle = gatt_context.cccd_information[i].characteristic_value_handle;
                    resource->server_att_req.cb = gatt_server_att_req_cb;
                    resource->server_att_req.original_param = resource;
                    att_req(&resource->server_att_req);
                    break;
                }
                else if(resource->cccd_value[i] & GATT_CCCD_NOTIFICATION_MASK) {
                    resource->cccd_value_in_process = &resource->cccd_value[i];
                    resource->cccd_value_index_in_process = i;
                    resource->server_att_req.id = ATT_REQ_HANDLE_VALUE_NTF;
                    resource->server_att_req.param.handle_value_ntf.gap_handle = resource->gap_handle;
                    resource->server_att_req.param.handle_value_ntf.Attribute_Handle = gatt_context.cccd_information[resource->cccd_value_index_in_process].characteristic_value_handle;
                    resource->server_att_req.cb = gatt_server_att_req_cb;
                    resource->server_att_req.original_param = resource;
                    att_req(&resource->server_att_req);
                    break;
                }
            }
        }
    }
}

void gatt_att_attribute_updated_cb(gap_handle_t gap_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len, void *original_param, uint8_t by_local)
{
    gatt_connection_resource_t *resource = (gatt_connection_resource_t *)gatt_context.resource_list;
    uint16_t i = 0;

    // 每个连接都要检查一下，远端是配置对应cccd，若配置则需要notification或indcation。
    while(resource) {
        for(i=0; i<gatt_context.cccd_information_num; i++) {
            if(gatt_context.cccd_information[i].characteristic_value_handle == Attribute_Handle) {
                gatt_context.cccd_information[i].characteristic_updated = true;
                gatt_try_to_process_next_characteristic_updated(resource);
                break;
            }
        }
        resource = (gatt_connection_resource_t *)resource->next;
    }
    // 调用上层updated_cb
    for(i=0; i<gatt_context.key_characteristic_num; i++) {
        if(gatt_context.key_characteristic[i].characteristic_value_handle == Attribute_Handle) {
            gatt_context.key_characteristic[i].updated_cb(gap_handle, Attribute_Handle, value, value_len, gatt_context.key_characteristic[i].original_param, by_local);
            break;
        }
    }
}

void gatt_key_characteristic_add(uint16_t characteristic_value_handle, gatt_characteristic_value_updated_cb_t updated_cb, void *original_param)
{
    if(gatt_context.key_characteristic_num < GATT_KEY_CHARACTERISTIC_MAX_NUM) {
        gatt_context.key_characteristic[gatt_context.key_characteristic_num].characteristic_value_handle = characteristic_value_handle;
        gatt_context.key_characteristic[gatt_context.key_characteristic_num].updated_cb = updated_cb;
        gatt_context.key_characteristic[gatt_context.key_characteristic_num].original_param = original_param;
        gatt_context.key_characteristic_num++;
    }
    else {
        DBG_EPRINTF("failed!!! key_characteristic_num=%d >= GATT_KEY_CHARACTERISTIC_MAX_NUM=%d\n", gatt_context.key_characteristic_num, GATT_KEY_CHARACTERISTIC_MAX_NUM);
    }
}

void gatt_try_to_process_next_req(gatt_connection_resource_t *resource)
{
    gatt_req_t *req = NULL;
    uint8_t req_valid = false;

    if(!resource->req_in_process) {
        req = (gatt_req_t *)resource->req_list;
        while(req && !req_valid) {
            if(req->id == GATT_REQ_LOCAL_ATTRIBUTE_UPDATE) {
                if(resource->state == GATT_CONNECTION_STATE_OPENED) {

                }
            }
            else if(req->id == GATT_REQ_REMOTE_ATTRIBUTE_READ) {
                if(resource->state == GATT_CONNECTION_STATE_OPENED) {

                }
            }
            else if(req->id == GATT_REQ_REMOTE_ATTRIBUTE_WRITE) {
                if(resource->state == GATT_CONNECTION_STATE_OPENED) {
                    req_valid = true;  // 请求有效退出while
                }
            }
            req = (gatt_req_t *)req->next;
        }
    }
}
