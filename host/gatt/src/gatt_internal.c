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
    gatt_connection_resource_t *resource = original_param;

    DBG_IPRINTF("gatt_client_att_req_cb: state=0x%x status=0x%x id=0x%x\n", resource->state, result->status, result->id);
    if(result->status == ATT_REQ_STATUS_SUCCEEDED) {
        gatt_caching_service_info_t *service_info = NULL;
        if(resource->state == GATT_CONNECTION_STATE_SERVICES_DISCOVER) {
            if(result->id == ATT_REQ_READ_BY_GROUP_TYPE_REQ) {
                att_pdu = result->param.read_by_group_type_req.att_pdu;
                pdu_len = result->param.read_by_group_type_req.pdu_len;
                if(att_pdu->Attribute_Opcode == ATT_READ_BY_GROUP_TYPE_RSP_OPCODE) {
                    att_read_by_group_type_rsp_parameter_tuple_t *tuple = att_pdu->parameters.read_by_group_type_rsp.tuple;
                    for(uint8_t i=0; (i+1)*att_pdu->parameters.read_by_group_type_rsp.Length<=(pdu_len-2); i++) {
                        // 将service信息存入caching
                        service_info = (gatt_caching_service_info_t *)resource->caching + resource->caching_service_num;
                        if(((uint8_t *)service_info + sizeof(gatt_caching_service_info_t)) > &resource->caching[GATT_CACHING_MAX_LEN]) {
                            DBG_EPRINTF("Out of cache space!!! %x > %x\r\n", ((uint8_t *)service_info + sizeof(gatt_caching_service_info_t)), &resource->caching[GATT_CACHING_MAX_LEN]);
                            break;
                        }
                        service_info->Attribute_Handle = tuple->Attribute_Handle;
                        service_info->End_Group_Handle = tuple->End_Group_Handle;
                        if(att_pdu->parameters.read_by_group_type_rsp.Length == 2/*sizeof(Attribute_Handles)*/ + 2/*sizeof(End_Group_Handle)*/ + sizeof(uuid16_t)/*Service_UUID*/) {
                            service_info->uuid_type = UUID_TYPE_16BIT;
                            service_info->Service_UUID.uuid16 = *(uuid16_t *)tuple->Attribute_Value;
                            tuple = (att_read_by_group_type_rsp_parameter_tuple_t *)((uint8_t *)tuple + 2/*sizeof(Attribute_Handles)*/ + 2/*sizeof(End_Group_Handle)*/ + sizeof(uuid16_t)/*Service_UUID*/);
                        }
                        else if(att_pdu->parameters.read_by_group_type_rsp.Length == 2/*sizeof(Attribute_Handles)*/ + 2/*sizeof(End_Group_Handle)*/ + sizeof(uuid128_t)/*Service_UUID*/) {
                            service_info->uuid_type = UUID_TYPE_128BIT;
                            memcpy(&service_info->Service_UUID.uuid128, tuple->Attribute_Value, sizeof(service_info->Service_UUID.uuid128));
                            tuple = (att_read_by_group_type_rsp_parameter_tuple_t *)((uint8_t *)tuple + 2/*sizeof(Attribute_Handles)*/ + 2/*sizeof(End_Group_Handle)*/ + sizeof(uuid128_t)/*Service_UUID*/);
                        }
                        else {
                            DBG_EPRINTF("Length = %x error!!!\n", att_pdu->parameters.read_by_group_type_rsp.Length);
                            break;
                        }
                        resource->caching_service_num++;
                        DBG_IPRINTF("Serivce: 0x%x 0x%x~0x%x\n", service_info->Service_UUID.uuid16, service_info->Attribute_Handle, service_info->End_Group_Handle);
                    }
                    if(service_info->End_Group_Handle == ATT_ATTRIBUTE_HANDLE_MAX) {
                        // 从首个service开始搜索
                        resource->service_index_being_searched = 0;
                        // 开始搜索当前service的include
                        service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                        // 首个service，那么include紧接该service_info之后
                        service_info->include_offset = resource->caching_service_num * sizeof(gatt_caching_service_info_t);
                        service_info->include_size = 0;
                        resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                        resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                        resource->client_att_req.param.read_by_type_req.Starting_Handle = service_info->Attribute_Handle;
                        resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                        resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_INCLUDE;
                        resource->client_att_req.cb = gatt_client_att_req_cb;
                        resource->client_att_req.original_param = resource;
                        resource->state = GATT_CONNECTION_STATE_INCLUDED_SERVICES_DISCOVER;
                        att_req(&resource->client_att_req);
                    }
                    else {
                        // 继续搜索所有Service
                        resource->client_att_req.id = ATT_REQ_READ_BY_GROUP_TYPE_REQ;
                        resource->client_att_req.param.read_by_group_type_req.gap_handle = resource->gap_handle;
                        resource->client_att_req.param.read_by_group_type_req.Starting_Handle = service_info->Attribute_Handle + 1;
                        resource->client_att_req.param.read_by_group_type_req.Ending_Handle = ATT_ATTRIBUTE_HANDLE_MAX;
                        resource->client_att_req.param.read_by_group_type_req.Attribute_Group_Type = UUID16_PRIMARY_SERVICE;
                        resource->client_att_req.cb = gatt_client_att_req_cb;
                        resource->client_att_req.original_param = resource;
                        att_req(&resource->client_att_req);
                    }
                }
                else if(att_pdu->Attribute_Opcode == ATT_ERROR_RSP_OPCODE) {
                    if((att_pdu->parameters.error_rsp.Request_Opcode_In_Error == ATT_READ_BY_GROUP_TYPE_REQ_OPCODE) && (att_pdu->parameters.error_rsp.Error_Code == ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND)) {
                        // 从首个service开始搜索
                        resource->service_index_being_searched = 0;
                        // 开始搜索当前service的include
                        service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                        // 首个service，那么include紧接该service_info之后
                        service_info->include_offset = resource->caching_service_num * sizeof(gatt_caching_service_info_t);
                        service_info->include_size = 0;
                        resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                        resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                        resource->client_att_req.param.read_by_type_req.Starting_Handle = service_info->Attribute_Handle;
                        resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                        resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_INCLUDE;
                        resource->client_att_req.cb = gatt_client_att_req_cb;
                        resource->client_att_req.original_param = resource;
                        resource->state = GATT_CONNECTION_STATE_INCLUDED_SERVICES_DISCOVER;
                        att_req(&resource->client_att_req);
                    }
                }
            }
        }
        else if(resource->state == GATT_CONNECTION_STATE_INCLUDED_SERVICES_DISCOVER) {
            if(result->id == ATT_REQ_READ_BY_TYPE_REQ) {
                att_pdu = result->param.read_by_type_req.att_pdu;
                pdu_len = result->param.read_by_type_req.pdu_len;
                if(att_pdu->Attribute_Opcode == ATT_READ_BY_TYPE_RSP_OPCODE) {
                    gatt_caching_include_info_t *include_info = NULL;
                    att_read_by_type_rsp_parameter_tuple_t *tuple = att_pdu->parameters.read_by_type_rsp.tuple;
                    service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                    // Length=8时为uuid16，可直接得到included service的uuid16。Length=6时为uuid128，还需使用ATT_READ_BY_TYPE_REQ读取included service的uuid128.
                    if(att_pdu->parameters.read_by_type_rsp.Length == 2/*sizeof(Attribute_Handles)*/ + 2/*sizeof(Included_Service_Attribute_Handle)*/ + 2/*sizeof(End_Group_Handle)*/ + sizeof(uuid16_t)/*Service_UUID*/) {
                        for(uint8_t i=0; (i+1)*att_pdu->parameters.read_by_group_type_rsp.Length<=(pdu_len-2); i++) {
                            include_info = (gatt_caching_include_info_t *)(resource->caching + service_info->include_offset + service_info->include_size);
                            include_info->Attribute_Handle = tuple->Attribute_Handle;
                            include_info->Included_Service_Attribute_Handle = *(uint16_t *)tuple->Attribute_Value;
                            include_info->End_Group_Handle = *(uint16_t *)(tuple->Attribute_Value + 2);
                            include_info->uuid_type = UUID_TYPE_16BIT;
                            include_info->Service_UUID.uuid16 = *(uuid16_t *)(tuple->Attribute_Value + 2 + 2);
                            service_info->include_size += sizeof(include_info->Attribute_Handle) + sizeof(include_info->Included_Service_Attribute_Handle) + sizeof(include_info->End_Group_Handle) + sizeof(include_info->uuid_type) + sizeof(include_info->Service_UUID.uuid16);
                            tuple = (att_read_by_type_rsp_parameter_tuple_t *)((uint8_t *)tuple + 2/*sizeof(Attribute_Handles)*/ + 2/*sizeof(Included_Service_Attribute_Handle)*/ + 2/*sizeof(End_Group_Handle)*/ + sizeof(uuid16_t)/*Service_UUID*/);
                            DBG_IPRINTF("include: 0x%x 0x%x~0x%x\n", include_info->Service_UUID.uuid16, include_info->Included_Service_Attribute_Handle, include_info->End_Group_Handle);
                        }
                        // 搜索当前service剩下的include
                        resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                        resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                        resource->client_att_req.param.read_by_type_req.Starting_Handle = include_info->Attribute_Handle + 1;
                        resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                        resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_INCLUDE;
                        resource->client_att_req.cb = gatt_client_att_req_cb;
                        resource->client_att_req.original_param = resource;
                        att_req(&resource->client_att_req);
                    }
                    else if(att_pdu->parameters.read_by_type_rsp.Length == 2/*sizeof(Attribute_Handles)*/ + 2/*sizeof(Included_Service_Attribute_Handle)*/ + 2/*sizeof(End_Group_Handle)*/) {
                        for(uint8_t i=0; (i+1)*att_pdu->parameters.read_by_type_rsp.Length<=(pdu_len-2); i++) {
                            include_info = (gatt_caching_include_info_t *)(resource->caching + service_info->include_offset + service_info->include_size);
                            include_info->Attribute_Handle = tuple->Attribute_Handle;
                            include_info->Included_Service_Attribute_Handle = *(uint16_t *)tuple->Attribute_Value;
                            include_info->End_Group_Handle = *(uint16_t *)(tuple->Attribute_Value + 2);
                            include_info->uuid_type = UUID_TYPE_128BIT;
                            // 使用ATT_REQ_READ_REQ读取到uuid128后再修改Service_UUID
                            service_info->include_size += sizeof(include_info->Attribute_Handle) + sizeof(include_info->Included_Service_Attribute_Handle) + sizeof(include_info->End_Group_Handle) + sizeof(include_info->uuid_type) + sizeof(include_info->Service_UUID.uuid128);
                            tuple = (att_read_by_type_rsp_parameter_tuple_t *)((uint8_t *)tuple + 2/*sizeof(Attribute_Handles)*/ + 2/*sizeof(Included_Service_Attribute_Handle)*/ + 2/*sizeof(End_Group_Handle)*/);
                        }
                        // 从首个uuid128 included service开始读
                        resource->include_offset_being_read = service_info->include_offset;
                        include_info = (gatt_caching_include_info_t *)(resource->caching + resource->include_offset_being_read);
                        resource->client_att_req.id = ATT_REQ_READ_REQ;
                        resource->client_att_req.param.read_req.gap_handle = resource->gap_handle;
                        resource->client_att_req.param.read_req.Attribute_Handle = include_info->Attribute_Handle;
                        resource->client_att_req.cb = gatt_client_att_req_cb;
                        resource->client_att_req.original_param = resource;
                        att_req(&resource->client_att_req);
                    }
                }
                else if(att_pdu->Attribute_Opcode == ATT_ERROR_RSP_OPCODE) {
                    if((att_pdu->parameters.error_rsp.Request_Opcode_In_Error == ATT_READ_BY_TYPE_REQ_OPCODE) && (att_pdu->parameters.error_rsp.Error_Code == ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND)) {
                        // 开始搜索当前service的Characteristic
                        service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                        // 更新characteristics_offset
                        service_info->characteristic_offset = service_info->include_offset + service_info->include_size;
                        service_info->characteristic_size = 0;
                        // 开始搜索当前service的首个Characteristic
                        resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                        resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                        resource->client_att_req.param.read_by_type_req.Starting_Handle = service_info->Attribute_Handle;
                        resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                        resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_CHARACTERISTIC;
                        resource->client_att_req.cb = gatt_client_att_req_cb;
                        resource->client_att_req.original_param = resource;
                        resource->state = GATT_CONNECTION_STATE_CHARACTERISTICS_DISCOVER;
                        att_req(&resource->client_att_req);
                    }
                }
            }
            else if(result->id == ATT_REQ_READ_REQ) {
                att_pdu = result->param.read_req.att_pdu;
                pdu_len = result->param.read_req.pdu_len;
                if(att_pdu->Attribute_Opcode == ATT_READ_RSP_OPCODE) {
                    gatt_caching_include_info_t *include_info = NULL;
                    service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                    include_info = (gatt_caching_include_info_t *)(resource->caching + resource->include_offset_being_read);
                    memcpy(&include_info->Service_UUID.uuid128, att_pdu->parameters.att_read_rsp.Attribute_Value, sizeof(include_info->Service_UUID.uuid128));
                    resource->include_offset_being_read += sizeof(include_info->Attribute_Handle) + sizeof(include_info->Included_Service_Attribute_Handle) + sizeof(include_info->End_Group_Handle) + sizeof(include_info->uuid_type) + sizeof(include_info->Service_UUID.uuid128);
                    if(resource->include_offset_being_read < (service_info->include_offset + service_info->include_size)) {
                        // 下一个included service还需读uuid128
                        resource->client_att_req.id = ATT_REQ_READ_REQ;
                        resource->client_att_req.param.read_req.gap_handle = resource->gap_handle;
                        resource->client_att_req.param.read_req.Attribute_Handle = ((gatt_caching_include_info_t *)((uint8_t *)include_info + service_info->include_size))->Attribute_Handle;
                        resource->client_att_req.cb = gatt_client_att_req_cb;
                        resource->client_att_req.original_param = resource;
                        att_req(&resource->client_att_req);
                    }
                    else {
                        // 没有included service需要读uuid128，搜索当前service剩下的include
                        include_info = (gatt_caching_include_info_t *)(resource->caching + service_info->include_offset + service_info->include_size);
                        resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                        resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                        resource->client_att_req.param.read_by_type_req.Starting_Handle = include_info->Attribute_Handle + 1;
                        resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                        resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_INCLUDE;
                        resource->client_att_req.cb = gatt_client_att_req_cb;
                        resource->client_att_req.original_param = resource;
                        att_req(&resource->client_att_req);
                    }
                }
            }
        }
        else if(resource->state == GATT_CONNECTION_STATE_CHARACTERISTICS_DISCOVER) {
            if(result->id == ATT_REQ_READ_BY_TYPE_REQ) {
                att_pdu = result->param.read_req.att_pdu;
                pdu_len = result->param.read_req.pdu_len;
                if(att_pdu->Attribute_Opcode == ATT_READ_BY_TYPE_RSP_OPCODE) {
                    gatt_caching_characteristic_info_t *characteristic_info = NULL;
                    att_read_by_type_rsp_parameter_tuple_t *tuple = att_pdu->parameters.read_by_type_rsp.tuple;
                    service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                    if(att_pdu->parameters.read_by_type_rsp.Length == 2/*sizeof(Attribute_Handles)*/ + 1/*sizeof(Characteristic_Properties)*/ + 2/*sizeof(Characteristic_Value_Attribute_Handle)*/ + sizeof(uuid16_t)/*Characteristic_UUID*/) {
                        for(uint8_t i=0; (i+1)*att_pdu->parameters.read_by_type_rsp.Length<=(pdu_len-2); i++) {
                            characteristic_info = (gatt_caching_characteristic_info_t *)(resource->caching + service_info->characteristic_offset + service_info->characteristic_size);
                            characteristic_info->Attribute_Handle = tuple->Attribute_Handle;
                            characteristic_info->Characteristic_Properties = *(uint8_t *)tuple->Attribute_Value;
                            characteristic_info->Characteristic_Value_Attribute_Handle = *(uint16_t *)(tuple->Attribute_Value + 1);
                            characteristic_info->uuid_type = UUID_TYPE_16BIT;
                            characteristic_info->Characteristic_UUID.uuid16 = *(uint16_t *)(tuple->Attribute_Value + 1 + 2);
                            service_info->characteristic_size += sizeof(gatt_caching_characteristic_info_t) - sizeof(uuid_t) + sizeof(uuid16_t);
                            tuple = (att_read_by_type_rsp_parameter_tuple_t *)((uint8_t *)tuple + 2/*sizeof(Attribute_Handles)*/ + 1/*sizeof(Characteristic_Properties)*/ + 2/*sizeof(Characteristic_Value_Attribute_Handle)*/ + sizeof(uuid16_t)/*Characteristic_UUID*/);
                            DBG_IPRINTF("characteristic: 0x%x Properties=0x%x Value_Attribute_Handle=0x%x uuid=0x%x addr=0x%x\n", characteristic_info->Attribute_Handle, characteristic_info->Characteristic_Properties, characteristic_info->Characteristic_Value_Attribute_Handle, characteristic_info->Characteristic_UUID.uuid16, characteristic_info);
                        }
                    }
                    else if(att_pdu->parameters.read_by_type_rsp.Length == 2/*sizeof(Attribute_Handles)*/ + 1/*sizeof(Characteristic_Properties)*/ + 2/*sizeof(Characteristic_Value_Attribute_Handle)*/ + sizeof(uuid128_t)/*Characteristic_UUID*/) {
                        for(uint8_t i=0; (i+1)*att_pdu->parameters.read_by_type_rsp.Length<=(pdu_len-2); i++) {
                            characteristic_info = (gatt_caching_characteristic_info_t *)(resource->caching + service_info->characteristic_offset + service_info->characteristic_size);
                            characteristic_info->Attribute_Handle = tuple->Attribute_Handle;
                            characteristic_info->Characteristic_Properties = *(uint8_t *)tuple->Attribute_Value;
                            characteristic_info->Characteristic_Value_Attribute_Handle = *(uint16_t *)(tuple->Attribute_Value + 1);
                            characteristic_info->uuid_type = UUID_TYPE_128BIT;
                            memcpy(&characteristic_info->Characteristic_UUID.uuid128, tuple->Attribute_Value + 1 + 2, sizeof(characteristic_info->Characteristic_UUID.uuid128));
                            service_info->characteristic_size += sizeof(gatt_caching_characteristic_info_t) - sizeof(uuid_t) + sizeof(uuid128_t);
                            tuple = (att_read_by_type_rsp_parameter_tuple_t *)((uint8_t *)tuple + 2/*sizeof(Attribute_Handles)*/ + 1/*sizeof(Characteristic_Properties)*/ + 2/*sizeof(Characteristic_Value_Attribute_Handle)*/ + sizeof(uuid128_t)/*Characteristic_UUID*/);
                            DBG_IPRINTF("characteristic: 0x%x Properties=0x%x Value_Attribute_Handle=0x%x uuid=0x%x addr=0x%x\n", characteristic_info->Attribute_Handle, characteristic_info->Characteristic_Properties, characteristic_info->Characteristic_Value_Attribute_Handle, characteristic_info->Characteristic_UUID.uuid16, characteristic_info);
                        }
                    }
                    // 继续搜索当前service的剩下Characteristic
                    resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                    resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                    resource->client_att_req.param.read_by_type_req.Starting_Handle = characteristic_info->Attribute_Handle + 1;
                    resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                    resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_CHARACTERISTIC;
                    resource->client_att_req.cb = gatt_client_att_req_cb;
                    resource->client_att_req.original_param = resource;
                    att_req(&resource->client_att_req);
                }
                else if(att_pdu->Attribute_Opcode == ATT_ERROR_RSP_OPCODE) {
                    DBG_IPRINTF("characteristic discover Request_Opcode_In_Error=0x%x\n", att_pdu->parameters.error_rsp.Request_Opcode_In_Error);
                    if((att_pdu->parameters.error_rsp.Request_Opcode_In_Error == ATT_READ_BY_TYPE_REQ_OPCODE) && (att_pdu->parameters.error_rsp.Error_Code == ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND)) {
                        gatt_caching_characteristic_info_t *characteristic_info = NULL;
                        service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                        // 从首个Characteristic开始搜索Descriptor
                        resource->characteristic_offset_being_found = service_info->characteristic_offset;
                        // 开始搜索当前service的Descriptor
                        for(; resource->characteristic_offset_being_found < (service_info->characteristic_offset + service_info->characteristic_size);) {
                            uint16_t characteristic_info_len = 0;
                            // 找到一个可能存在Descriptor的characteristic
                            characteristic_info = (gatt_caching_characteristic_info_t *)(resource->caching + resource->characteristic_offset_being_found);
                            characteristic_info_len = sizeof(gatt_caching_characteristic_info_t) - sizeof(uuid_t) + (characteristic_info->uuid_type == UUID_TYPE_16BIT ? sizeof(uuid16_t) : sizeof(uuid128_t));
                            // The ATT_FIND_INFORMATION_REQ PDU shall be used with the Starting Handle set to the handle of the specified characteristic value + 1 and the
                            // Ending Handle set to the ending handle of the specified characteristic.
                            // A characteristic definition ends at the start of the next characteristic declaration or service declaration or after the maximum Attribute Handle.
                            if((resource->characteristic_offset_being_found + characteristic_info_len) < (service_info->characteristic_offset + service_info->characteristic_size)) {
                                // 下一个是characteristic
                                gatt_caching_characteristic_info_t *next_characteristic_info = (gatt_caching_characteristic_info_t *)((uint8_t *)characteristic_info + characteristic_info_len);
                                if((next_characteristic_info->Attribute_Handle - 1) >= (characteristic_info->Characteristic_Value_Attribute_Handle + 1)) {
                                    // 可能存在Descriptor
                                    resource->client_att_req.id = ATT_REQ_FIND_INFORMATION_REQ;
                                    resource->client_att_req.param.find_information_req.gap_handle = resource->gap_handle;
                                    resource->client_att_req.param.find_information_req.Starting_Handle = characteristic_info->Characteristic_Value_Attribute_Handle + 1;
                                    resource->client_att_req.param.find_information_req.Ending_Handle = next_characteristic_info->Attribute_Handle - 1;
                                    resource->client_att_req.cb = gatt_client_att_req_cb;
                                    resource->client_att_req.original_param = resource;
                                    resource->state = GATT_CONNECTION_STATE_DESCRIPTOR_DISCOVER;
                                    att_req(&resource->client_att_req);
                                    break;
                                }
                            }
                            else {
                                // 最后一个characteristic
                                if(service_info->End_Group_Handle >= (characteristic_info->Characteristic_Value_Attribute_Handle + 1)) {
                                    // 可能存在Descriptor
                                    resource->client_att_req.id = ATT_REQ_FIND_INFORMATION_REQ;
                                    resource->client_att_req.param.find_information_req.gap_handle = resource->gap_handle;
                                    resource->client_att_req.param.find_information_req.Starting_Handle = characteristic_info->Characteristic_Value_Attribute_Handle + 1;
                                    resource->client_att_req.param.find_information_req.Ending_Handle = service_info->End_Group_Handle;
                                    resource->client_att_req.cb = gatt_client_att_req_cb;
                                    resource->client_att_req.original_param = resource;
                                    resource->state = GATT_CONNECTION_STATE_DESCRIPTOR_DISCOVER;
                                    att_req(&resource->client_att_req);
                                    break;
                                }
                            }
                            resource->characteristic_offset_being_found += characteristic_info_len;
                        }
                        if(resource->characteristic_offset_being_found == (service_info->characteristic_offset + service_info->characteristic_size)) {
                            // 当前service没有Descriptor
                            DBG_IPRINTF("service_index_being_searched=%x discover completed\n", resource->service_index_being_searched);
                            resource->service_index_being_searched++;  // 搜索下一个service
                            if(resource->service_index_being_searched == resource->caching_service_num) {
                                // 所有service完成搜索
                                resource->state = GATT_CONNECTION_STATE_OPENED;
                                // CALL EVT CB
                                gatt_context.evt_param.opened.gap_handle = resource->gap_handle;
                                gatt_call_evt_handler(GATT_EVT_OPENED, &gatt_context.evt_param);
                            }
                            else {
                                gatt_caching_service_info_t *pre_service_info = NULL;
                                // 开始搜索当前service的include
                                service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                                // 不是首个service，所以它的include跟在前一个service的characteristic之后
                                pre_service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched - 1;
                                service_info->include_offset = pre_service_info->characteristic_offset + pre_service_info->characteristic_size;
                                service_info->include_size = 0;
                                resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                                resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                                resource->client_att_req.param.read_by_type_req.Starting_Handle = service_info->Attribute_Handle;
                                resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                                resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_INCLUDE;
                                resource->client_att_req.cb = gatt_client_att_req_cb;
                                resource->client_att_req.original_param = resource;
                                resource->state = GATT_CONNECTION_STATE_INCLUDED_SERVICES_DISCOVER;
                                att_req(&resource->client_att_req);
                            }
                        }
                    }
                }
            }
        }
        else if(resource->state == GATT_CONNECTION_STATE_DESCRIPTOR_DISCOVER) {
            att_pdu = result->param.find_information_req.att_pdu;
            pdu_len = result->param.find_information_req.pdu_len;
            if(result->id == ATT_REQ_FIND_INFORMATION_REQ) {
                gatt_caching_characteristic_info_t *characteristic_info = NULL;
                service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                characteristic_info = (gatt_caching_characteristic_info_t *)(resource->caching + resource->characteristic_offset_being_found);
                if(att_pdu->Attribute_Opcode == ATT_FIND_INFORMATION_RSP_OPCODE) {
                    if(att_pdu->parameters.find_information_rsp.Format == 0x01) {
                        // A list of 1 or more handles with their 16-bit Bluetooth UUIDs
                        handle_and_16bit_bluetooth_uuid_t *tmp = (handle_and_16bit_bluetooth_uuid_t *)((uint8_t *)att_pdu->parameters.find_information_rsp.tuple);
                        for(; (uint8_t *)tmp < ((uint8_t *)att_pdu + pdu_len); tmp++) {
                            if(tmp->uuid16 == UUID16_CHARACTERISTIC_EXTENDED_PROPERTIES) {
                                characteristic_info->Characteristic_Extended_Properties_Handle = tmp->Handle;
                            }
                            else if(tmp->uuid16 == UUID16_CHARACTERISTIC_USER_DESCRIPTION) {
                                characteristic_info->Characteristic_User_Description_Handle = tmp->Handle;
                            }
                            else if(tmp->uuid16 == UUID16_CLIENT_CHARACTERISTIC_CONFIGURATION) {
                                characteristic_info->Client_Characteristic_Configuration_Handle = tmp->Handle;
                            }
                            else if(tmp->uuid16 == UUID16_SERVER_CHARACTERISTIC_CONFIGURATION) {
                                characteristic_info->Server_Characteristic_Configuration_Handle = tmp->Handle;
                            }
                            else if(tmp->uuid16 == UUID16_CHARACTERISTIC_PRESENTATION_FORMAT) {
                                characteristic_info->Characteristic_Presentation_Format_Handle = tmp->Handle;
                            }
                            else if(tmp->uuid16 == UUID16_CHARACTERISTIC_AGGREGATE_FORMAT) {
                                characteristic_info->Characteristic_Aggregate_Format_Handle = tmp->Handle;
                            }
                        }
                        // 更新characteristic_offset_being_found
                        resource->characteristic_offset_being_found += sizeof(gatt_caching_characteristic_info_t) - sizeof(uuid_t) + (characteristic_info->uuid_type == UUID_TYPE_16BIT ? sizeof(uuid16_t) : sizeof(uuid128_t));;
                        // 继续搜索当前service剩下的Descriptor
                        for(; resource->characteristic_offset_being_found < (service_info->characteristic_offset + service_info->characteristic_size);) {
                            uint16_t characteristic_info_len = 0;
                            // 找到一个可能存在Descriptor的characteristic
                            characteristic_info = (gatt_caching_characteristic_info_t *)(resource->caching + resource->characteristic_offset_being_found);
                            characteristic_info_len = sizeof(gatt_caching_characteristic_info_t) - sizeof(uuid_t) + (characteristic_info->uuid_type == UUID_TYPE_16BIT ? sizeof(uuid16_t) : sizeof(uuid128_t));
                            // The ATT_FIND_INFORMATION_REQ PDU shall be used with the Starting Handle set to the handle of the specified characteristic value + 1 and the
                            // Ending Handle set to the ending handle of the specified characteristic.
                            // A characteristic definition ends at the start of the next characteristic declaration or service declaration or after the maximum Attribute Handle.
                            if((resource->characteristic_offset_being_found + characteristic_info_len) < (service_info->characteristic_offset + service_info->characteristic_size)) {
                                // 下一个是characteristic
                                gatt_caching_characteristic_info_t *next_characteristic_info = (gatt_caching_characteristic_info_t *)((uint8_t *)characteristic_info + characteristic_info_len);
                                if((next_characteristic_info->Attribute_Handle - 1) >= (characteristic_info->Characteristic_Value_Attribute_Handle + 1)) {
                                    // 可能存在Descriptor
                                    resource->client_att_req.id = ATT_REQ_FIND_INFORMATION_REQ;
                                    resource->client_att_req.param.find_information_req.gap_handle = resource->gap_handle;
                                    resource->client_att_req.param.find_information_req.Starting_Handle = characteristic_info->Characteristic_Value_Attribute_Handle + 1;
                                    resource->client_att_req.param.find_information_req.Ending_Handle = next_characteristic_info->Attribute_Handle - 1;
                                    resource->client_att_req.cb = gatt_client_att_req_cb;
                                    resource->client_att_req.original_param = resource;
                                    resource->state = GATT_CONNECTION_STATE_DESCRIPTOR_DISCOVER;
                                    att_req(&resource->client_att_req);
                                    break;
                                }
                            }
                            else {
                                // 最后一个characteristic
                                if(service_info->End_Group_Handle >= (characteristic_info->Characteristic_Value_Attribute_Handle + 1)) {
                                    // 可能存在Descriptor
                                    if(service_info->Service_UUID.uuid16 == 0xFDAA) {
                                        DBG_IPRINTF("service: 0xFDAA Attribute_Handle=0x%x End_Group_Handle=0x%x characteristic_info: 0x%x Attribute_Handle=0x%x Characteristic_Value_Attribute_Handle=0x%x\n", service_info->Attribute_Handle, service_info->End_Group_Handle, characteristic_info, characteristic_info->Attribute_Handle, characteristic_info->Characteristic_Value_Attribute_Handle);
                                    }
                                    resource->client_att_req.id = ATT_REQ_FIND_INFORMATION_REQ;
                                    resource->client_att_req.param.find_information_req.gap_handle = resource->gap_handle;
                                    resource->client_att_req.param.find_information_req.Starting_Handle = characteristic_info->Characteristic_Value_Attribute_Handle + 1;
                                    resource->client_att_req.param.find_information_req.Ending_Handle = service_info->End_Group_Handle;
                                    resource->client_att_req.cb = gatt_client_att_req_cb;
                                    resource->client_att_req.original_param = resource;
                                    resource->state = GATT_CONNECTION_STATE_DESCRIPTOR_DISCOVER;
                                    att_req(&resource->client_att_req);
                                    break;
                                }
                            }
                            resource->characteristic_offset_being_found += characteristic_info_len;
                        }
                        if(resource->characteristic_offset_being_found == (service_info->characteristic_offset + service_info->characteristic_size)) {
                            // 当前service没有Descriptor
                            resource->service_index_being_searched++;  // 搜索下一个service
                            if(resource->service_index_being_searched == resource->caching_service_num) {
                                // 所有service完成搜索
                                resource->state = GATT_CONNECTION_STATE_OPENED;
                                // CALL EVT CB
                                gatt_context.evt_param.opened.gap_handle = resource->gap_handle;
                                gatt_call_evt_handler(GATT_EVT_OPENED, &gatt_context.evt_param);
                            }
                            else {
                                gatt_caching_service_info_t *pre_service_info = NULL;
                                // 开始搜索当前service的include
                                service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                                // 如果不是首个service，那么include紧接前一个service的characteristic之后
                                pre_service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched - 1;
                                service_info->include_offset = pre_service_info->characteristic_offset + pre_service_info->characteristic_size;
                                service_info->include_size = 0;
                                resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                                resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                                resource->client_att_req.param.read_by_type_req.Starting_Handle = service_info->Attribute_Handle;
                                resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                                resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_INCLUDE;
                                resource->client_att_req.cb = gatt_client_att_req_cb;
                                resource->client_att_req.original_param = resource;
                                resource->state = GATT_CONNECTION_STATE_INCLUDED_SERVICES_DISCOVER;
                                att_req(&resource->client_att_req);
                            }
                        }
                    }
                }
                else if(att_pdu->Attribute_Opcode == ATT_ERROR_RSP_OPCODE) {
                    if((att_pdu->parameters.error_rsp.Request_Opcode_In_Error == ATT_FIND_INFORMATION_REQ_OPCODE) && (att_pdu->parameters.error_rsp.Error_Code == ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND)) {
                        // 更新characteristic_offset_being_found
                        resource->characteristic_offset_being_found += sizeof(gatt_caching_characteristic_info_t) - sizeof(uuid_t) + (characteristic_info->uuid_type == UUID_TYPE_16BIT ? sizeof(uuid16_t) : sizeof(uuid128_t));;
                        // 继续搜索当前service剩下的Descriptor
                        for(; resource->characteristic_offset_being_found < (service_info->characteristic_offset + service_info->characteristic_size);) {
                            uint16_t characteristic_info_len = 0;
                            // 找到一个可能存在Descriptor的characteristic
                            characteristic_info = (gatt_caching_characteristic_info_t *)(resource->caching + resource->characteristic_offset_being_found);
                            characteristic_info_len = sizeof(gatt_caching_characteristic_info_t) - sizeof(uuid_t) + (characteristic_info->uuid_type == UUID_TYPE_16BIT ? sizeof(uuid16_t) : sizeof(uuid128_t));
                            // The ATT_FIND_INFORMATION_REQ PDU shall be used with the Starting Handle set to the handle of the specified characteristic value + 1 and the
                            // Ending Handle set to the ending handle of the specified characteristic.
                            // A characteristic definition ends at the start of the next characteristic declaration or service declaration or after the maximum Attribute Handle.
                            if((resource->characteristic_offset_being_found + characteristic_info_len) < (service_info->characteristic_offset + service_info->characteristic_size)) {
                                // 下一个是characteristic
                                gatt_caching_characteristic_info_t *next_characteristic_info = (gatt_caching_characteristic_info_t *)((uint8_t *)characteristic_info + characteristic_info_len);
                                if((next_characteristic_info->Attribute_Handle - 1) >= (characteristic_info->Characteristic_Value_Attribute_Handle + 1)) {
                                    // 可能存在Descriptor
                                    resource->client_att_req.id = ATT_REQ_FIND_INFORMATION_REQ;
                                    resource->client_att_req.param.find_information_req.gap_handle = resource->gap_handle;
                                    resource->client_att_req.param.find_information_req.Starting_Handle = characteristic_info->Characteristic_Value_Attribute_Handle + 1;
                                    resource->client_att_req.param.find_information_req.Ending_Handle = next_characteristic_info->Attribute_Handle - 1;
                                    resource->client_att_req.cb = gatt_client_att_req_cb;
                                    resource->client_att_req.original_param = resource;
                                    resource->state = GATT_CONNECTION_STATE_DESCRIPTOR_DISCOVER;
                                    att_req(&resource->client_att_req);
                                    break;
                                }
                            }
                            else {
                                // 最后一个characteristic
                                if(service_info->End_Group_Handle >= (characteristic_info->Characteristic_Value_Attribute_Handle + 1)) {
                                    // 可能存在Descriptor
                                    if(service_info->Service_UUID.uuid16 == 0xFDAA) {
                                        DBG_IPRINTF("service: 0xFDAA Attribute_Handle=0x%x End_Group_Handle=0x%x characteristic_info: 0x%x Attribute_Handle=0x%x Characteristic_Value_Attribute_Handle=0x%x\n", service_info->Attribute_Handle, service_info->End_Group_Handle, characteristic_info, characteristic_info->Attribute_Handle, characteristic_info->Characteristic_Value_Attribute_Handle);
                                    }
                                    resource->client_att_req.id = ATT_REQ_FIND_INFORMATION_REQ;
                                    resource->client_att_req.param.find_information_req.gap_handle = resource->gap_handle;
                                    resource->client_att_req.param.find_information_req.Starting_Handle = characteristic_info->Characteristic_Value_Attribute_Handle + 1;
                                    resource->client_att_req.param.find_information_req.Ending_Handle = service_info->End_Group_Handle;
                                    resource->client_att_req.cb = gatt_client_att_req_cb;
                                    resource->client_att_req.original_param = resource;
                                    resource->state = GATT_CONNECTION_STATE_DESCRIPTOR_DISCOVER;
                                    att_req(&resource->client_att_req);
                                    break;
                                }
                            }
                            resource->characteristic_offset_being_found += characteristic_info_len;
                        }
                        if(resource->characteristic_offset_being_found == (service_info->characteristic_offset + service_info->characteristic_size)) {
                            // 当前service没有Descriptor
                            resource->service_index_being_searched++;  // 搜索下一个service
                            if(resource->service_index_being_searched == resource->caching_service_num) {
                                // 所有service完成搜索
                                resource->state = GATT_CONNECTION_STATE_OPENED;
                                // CALL EVT CB
                                gatt_context.evt_param.opened.gap_handle = resource->gap_handle;
                                gatt_call_evt_handler(GATT_EVT_OPENED, &gatt_context.evt_param);
                            }
                            else {
                                gatt_caching_service_info_t *pre_service_info = NULL;
                                // 开始搜索当前service的include
                                service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched;
                                // 如果不是首个service，那么include紧接前一个service的characteristic之后
                                pre_service_info = (gatt_caching_service_info_t *)resource->caching + resource->service_index_being_searched - 1;
                                service_info->include_offset = pre_service_info->characteristic_offset + pre_service_info->characteristic_size;
                                service_info->include_size = 0;
                                resource->client_att_req.id = ATT_REQ_READ_BY_TYPE_REQ;
                                resource->client_att_req.param.read_by_type_req.gap_handle = resource->gap_handle;
                                resource->client_att_req.param.read_by_type_req.Starting_Handle = service_info->Attribute_Handle;
                                resource->client_att_req.param.read_by_type_req.Ending_Handle = service_info->End_Group_Handle;
                                resource->client_att_req.param.read_by_type_req.Attribute_Type = UUID16_INCLUDE;
                                resource->client_att_req.cb = gatt_client_att_req_cb;
                                resource->client_att_req.original_param = resource;
                                resource->state = GATT_CONNECTION_STATE_INCLUDED_SERVICES_DISCOVER;
                                att_req(&resource->client_att_req);
                            }
                        }
                    }
                }
            }
        }
    }
}

void gatt_att_evt_handle(att_evt_id_t evt_id, att_evt_param_t *evt_param, void *original_param)
{
    if(evt_id == ATT_EVT_OPENED) {
        // gatt_connection_resource_t *resource = NULL;
        // resource = gatt_connection_resource_get(evt_param->opened.gap_handle);
        // resource->caching_service_num = 0;
        // // 开始搜索所有Service
        // resource->client_att_req.id = ATT_REQ_READ_BY_GROUP_TYPE_REQ;
        // resource->client_att_req.param.read_by_group_type_req.gap_handle = evt_param->opened.gap_handle;
        // resource->client_att_req.param.read_by_group_type_req.Starting_Handle = ATT_ATTRIBUTE_HANDLE_MIN;
        // resource->client_att_req.param.read_by_group_type_req.Ending_Handle = ATT_ATTRIBUTE_HANDLE_MAX;
        // resource->client_att_req.param.read_by_group_type_req.Attribute_Group_Type = UUID16_PRIMARY_SERVICE;
        // resource->client_att_req.cb = gatt_client_att_req_cb;
        // resource->client_att_req.original_param = resource;
        // resource->state = GATT_CONNECTION_STATE_SERVICES_DISCOVER;
        // att_req(&resource->client_att_req);
    }
}

void gatt_sm_evt_handle(sm_evt_id_t evt_id, sm_evt_param_t *evt_param, void *original_param)
{
    if(evt_id == SM_EVT_SECURITY_ESTABLISHED) {
        gatt_connection_resource_t *resource = NULL;
        resource = gatt_connection_resource_get(evt_param->security_established.gap_handle);
        resource->caching_service_num = 0;
        // 开始搜索所有Service
        resource->client_att_req.id = ATT_REQ_READ_BY_GROUP_TYPE_REQ;
        resource->client_att_req.param.read_by_group_type_req.gap_handle = evt_param->security_established.gap_handle;
        resource->client_att_req.param.read_by_group_type_req.Starting_Handle = ATT_ATTRIBUTE_HANDLE_MIN;
        resource->client_att_req.param.read_by_group_type_req.Ending_Handle = ATT_ATTRIBUTE_HANDLE_MAX;
        resource->client_att_req.param.read_by_group_type_req.Attribute_Group_Type = UUID16_PRIMARY_SERVICE;
        resource->client_att_req.cb = gatt_client_att_req_cb;
        resource->client_att_req.original_param = resource;
        resource->state = GATT_CONNECTION_STATE_SERVICES_DISCOVER;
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

void gatt_call_evt_handler(gatt_evt_id_t evt_id, gatt_evt_param_t *evt_param)
{
    node_t *node_tmp = gatt_context.evt_handler_list;
    gatt_evt_handler_node_t *handler_node = NULL;

    DBG_IPRINTF("gatt_call_evt_handler: evt_id=0x%x\n", evt_id);
    while(node_tmp) {
        handler_node = (gatt_evt_handler_node_t *)node_tmp;
        handler_node->handle(evt_id, evt_param, handler_node->original_param);
        node_tmp = node_tmp->next;
    }
}

