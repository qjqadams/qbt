#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "att_internal.h"

att_context_t att_context = {0};

att_connection_resource_t *att_connection_resource_get(gap_handle_t gap_handle)
{
    att_connection_resource_t *resource = (att_connection_resource_t *)att_context.resource_list;

    while(resource) {
        if(resource->gap_handle == gap_handle) {
            return resource;
        }
        resource = (att_connection_resource_t *)resource->next;
    }
    return NULL;
}

att_connection_resource_t *att_connection_resource_get_by_bearer(att_bearer_t *bearer)
{
    att_connection_resource_t *resource = (att_connection_resource_t *)att_context.resource_list;

    while(resource) {
        if(&resource->bearer == bearer /*|| resource->enhanced_bearer == bearer*/) {
            return resource;
        }
        resource = (att_connection_resource_t *)resource->next;
    }
    return NULL;
}

// =====================================================
// req相关函数
// =====================================================
void att_req_completed(att_bearer_t *bearer, att_req_result_t *result)
{
    att_req_t *req_in_process = bearer->req_in_process;

    remove_node_form_list(&bearer->req_list, (node_t *)bearer->req_in_process);
    bearer->req_in_process = NULL;
    if(req_in_process->cb) {
        result->id = req_in_process->id;
        req_in_process->cb(req_in_process->original_param, result);
    }
    att_try_to_process_next_req(bearer);
}

void att_l2cap_req_cb(void *original_param, l2cap_req_result_t *result)
{
    if(result->id == L2CAP_REQ_SEND) {
        if(result->status == L2CAP_REQ_STATUS_SUCCEEDED) {
            att_bearer_t *bearer = original_param;
            att_req_t *req_in_process = bearer->req_in_process;
            if(req_in_process) {
                if(req_in_process->id == ATT_REQ_HANDLE_VALUE_NTF) {
                    att_connection_resource_t *resource = att_connection_resource_get_by_bearer(bearer);
                    att_context.req_result.id = ATT_REQ_HANDLE_VALUE_NTF;
                    att_context.req_result.param.handle_value_ntf.gap_handle = resource->gap_handle;
                    att_context.req_result.status = ATT_REQ_STATUS_SUCCEEDED;
                    att_req_completed(bearer, &att_context.req_result);
                }
            }
        }
        else {
            DBG_EPRINTF("L2CAP_REQ_SEND failed!!!\n");
        }
    }

}

void att_try_to_process_next_req(att_bearer_t *bearer)
{
    att_req_t *req = NULL;
    uint8_t req_valid = false;

    if(!bearer->req_in_process) {
        req = (att_req_t *)bearer->req_list;
        att_pdu_t *send_pdu = NULL;
        uint16_t send_pdu_len = 0;
        while(req && !req_valid) {
            if(req->id == ATT_REQ_HANDLE_VALUE_NTF) {
                if(bearer->server_state == ATT_SERVER_OPENED) {
                    att_attribute_t *attribute = NULL;
                    req_valid = true;  // 请求有效退出while
                    bearer->req_in_process = req;
                    // send att pdu
                    send_pdu = (att_pdu_t *)bearer->server_send_buffer;
                    send_pdu->Attribute_Opcode = ATT_HANDLE_VALUE_NTF_OPCODE;
                    send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                    send_pdu->parameters.handle_value_ntf.Attribute_Handle = req->param.handle_value_ntf.Attribute_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.handle_value_ntf.Attribute_Handle);
                    // If the attribute value is longer than (ATT_MTU-3) octets, then only the first
                    // (ATT_MTU-3) octets of this attributes value can be sent in a notification.
                    attribute = att_attribute_get(req->param.handle_value_ntf.Attribute_Handle);
                    if((bearer->mtu - 3) > attribute->value_len) {
                        memcpy(send_pdu->parameters.handle_value_ntf.Attribute_Value, attribute->value, attribute->value_len);
                        send_pdu_len += attribute->value_len;
                    }
                    else {
                        memcpy(send_pdu->parameters.handle_value_ntf.Attribute_Value, attribute->value, bearer->mtu - 3);
                        send_pdu_len += bearer->mtu - 3;
                    }
                    bearer->client_l2cap_req_node.id = L2CAP_REQ_SEND;
                    bearer->client_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
                    bearer->client_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                    bearer->client_l2cap_req_node.param.send.len = send_pdu_len;
                    bearer->client_l2cap_req_node.cb = att_l2cap_req_cb;
                    bearer->client_l2cap_req_node.original_param = bearer;
                    DBG_IPRINTF("att_try_to_process_next_req: ATT_REQ_HANDLE_VALUE_NTF\n");
                    l2cap_req(&bearer->client_l2cap_req_node);
                }
            }
            else if(req->id == ATT_REQ_HANDLE_VALUE_IND) {
                if(bearer->server_state == ATT_SERVER_OPENED) {
                    att_attribute_t *attribute = NULL;
                    req_valid = true;  // 请求有效退出while
                    bearer->req_in_process = req;
                    // send att pdu
                    send_pdu = (att_pdu_t *)bearer->server_send_buffer;
                    send_pdu->Attribute_Opcode = ATT_HANDLE_VALUE_IND_OPCODE;
                    send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                    send_pdu->parameters.handle_value_ind.Attribute_Handle = req->param.handle_value_ind.Attribute_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.handle_value_ind.Attribute_Handle);
                    // If the attribute value is longer than (ATT_MTU-3) octets, then only the first
                    // (ATT_MTU - 3) octets of this attributes value can be sent in an indication.
                    attribute = att_attribute_get(req->param.handle_value_ind.Attribute_Handle);
                    if((bearer->mtu - 3) > attribute->value_len) {
                        memcpy(send_pdu->parameters.handle_value_ind.Attribute_Value, attribute->value, attribute->value_len);
                        send_pdu_len += attribute->value_len;
                    }
                    else {
                        memcpy(send_pdu->parameters.handle_value_ind.Attribute_Value, attribute->value, bearer->mtu - 3);
                        send_pdu_len += bearer->mtu - 3;
                    }
                    bearer->client_l2cap_req_node.id = L2CAP_REQ_SEND;
                    bearer->client_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
                    bearer->client_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                    bearer->client_l2cap_req_node.param.send.len = send_pdu_len;
                    bearer->client_l2cap_req_node.cb = NULL;
                    bearer->client_l2cap_req_node.original_param = NULL;
                    DBG_IPRINTF("att_try_to_process_next_req: ATT_REQ_HANDLE_VALUE_IND\n");
                    l2cap_req(&bearer->client_l2cap_req_node);
                }
            }
            else if(req->id == ATT_REQ_READ_BY_GROUP_TYPE_REQ) {
                if(bearer->server_state == ATT_SERVER_OPENED) {
                    req_valid = true;  // 请求有效退出while
                    bearer->req_in_process = req;
                    // send att pdu
                    send_pdu = (att_pdu_t *)bearer->server_send_buffer;
                    send_pdu->Attribute_Opcode = ATT_READ_BY_GROUP_TYPE_REQ_OPCODE;
                    send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                    send_pdu->parameters.read_by_group_type_req.Starting_Handle = req->param.read_by_group_type_req.Starting_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.read_by_group_type_req.Starting_Handle);
                    send_pdu->parameters.read_by_group_type_req.Ending_Handle = req->param.read_by_group_type_req.Ending_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.read_by_group_type_req.Ending_Handle);
                    *(uuid16_t *)send_pdu->parameters.read_by_group_type_req.Attribute_Group_Type = req->param.read_by_group_type_req.Attribute_Group_Type;
                    send_pdu_len += sizeof(uuid16_t);
                    bearer->client_l2cap_req_node.id = L2CAP_REQ_SEND;
                    bearer->client_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
                    bearer->client_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                    bearer->client_l2cap_req_node.param.send.len = send_pdu_len;
                    bearer->client_l2cap_req_node.cb = NULL;
                    bearer->client_l2cap_req_node.original_param = NULL;
                    DBG_IPRINTF("att_try_to_process_next_req: ATT_REQ_READ_BY_GROUP_TYPE_REQ\n");
                    l2cap_req(&bearer->client_l2cap_req_node);
                }
            }
            else if(req->id == ATT_REQ_READ_BY_TYPE_REQ) {
                if(bearer->server_state == ATT_SERVER_OPENED) {
                    req_valid = true;  // 请求有效退出while
                    bearer->req_in_process = req;
                    // send att pdu
                    send_pdu = (att_pdu_t *)bearer->server_send_buffer;
                    send_pdu->Attribute_Opcode = ATT_READ_BY_TYPE_REQ_OPCODE;
                    send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                    send_pdu->parameters.read_by_type_req.Starting_Handle = req->param.read_by_type_req.Starting_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.read_by_type_req.Starting_Handle);
                    send_pdu->parameters.read_by_type_req.Ending_Handle = req->param.read_by_type_req.Ending_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.read_by_type_req.Ending_Handle);
                    *(uuid16_t *)send_pdu->parameters.read_by_type_req.Attribute_Type = req->param.read_by_type_req.Attribute_Type;
                    send_pdu_len += sizeof(uuid16_t);
                    bearer->client_l2cap_req_node.id = L2CAP_REQ_SEND;
                    bearer->client_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
                    bearer->client_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                    bearer->client_l2cap_req_node.param.send.len = send_pdu_len;
                    bearer->client_l2cap_req_node.cb = NULL;
                    bearer->client_l2cap_req_node.original_param = NULL;
                    DBG_IPRINTF("att_try_to_process_next_req: ATT_REQ_READ_BY_TYPE_REQ\n");
                    l2cap_req(&bearer->client_l2cap_req_node);
                }
            }
            else if(req->id == ATT_REQ_READ_REQ) {
                if(bearer->server_state == ATT_SERVER_OPENED) {
                    req_valid = true;  // 请求有效退出while
                    bearer->req_in_process = req;
                    // send att pdu
                    send_pdu = (att_pdu_t *)bearer->server_send_buffer;
                    send_pdu->Attribute_Opcode = ATT_READ_REQ_OPCODE;
                    send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                    send_pdu->parameters.att_read_req.Attribute_Handle = req->param.read_req.Attribute_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.att_read_req.Attribute_Handle);
                    bearer->client_l2cap_req_node.id = L2CAP_REQ_SEND;
                    bearer->client_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
                    bearer->client_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                    bearer->client_l2cap_req_node.param.send.len = send_pdu_len;
                    bearer->client_l2cap_req_node.cb = NULL;
                    bearer->client_l2cap_req_node.original_param = NULL;
                    DBG_IPRINTF("att_try_to_process_next_req: ATT_REQ_READ_REQ\n");
                    l2cap_req(&bearer->client_l2cap_req_node);
                }
            }
            else if(req->id == ATT_REQ_FIND_INFORMATION_REQ) {
                if(bearer->server_state == ATT_SERVER_OPENED) {
                    req_valid = true;  // 请求有效退出while
                    bearer->req_in_process = req;
                    // send att pdu
                    send_pdu = (att_pdu_t *)bearer->server_send_buffer;
                    send_pdu->Attribute_Opcode = ATT_FIND_INFORMATION_REQ_OPCODE;
                    send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                    send_pdu->parameters.find_information_req.Starting_Handle = req->param.find_information_req.Starting_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.find_information_req.Starting_Handle);
                    send_pdu->parameters.find_information_req.Ending_Handle = req->param.find_information_req.Ending_Handle;
                    send_pdu_len += sizeof(send_pdu->parameters.find_information_req.Ending_Handle);
                    bearer->client_l2cap_req_node.id = L2CAP_REQ_SEND;
                    bearer->client_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
                    bearer->client_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
                    bearer->client_l2cap_req_node.param.send.len = send_pdu_len;
                    bearer->client_l2cap_req_node.cb = NULL;
                    bearer->client_l2cap_req_node.original_param = NULL;
                    DBG_IPRINTF("att_try_to_process_next_req: ATT_REQ_FIND_INFORMATION_REQ\n");
                    l2cap_req(&bearer->client_l2cap_req_node);
                }
            }
            req = (att_req_t *)req->next;
        }
    }
}

void att_l2cap_channel_connected_cb(void *original_param, uint16_t send_mtu, uint16_t receive_mtu)
{
    att_bearer_t *bearer = original_param;

    if(bearer->bearer_type == ATT_BEARER_UNENHANCED) {
        // UNENHANCED BEARER需要MTU Exchange
        // att_pdu_t *send_pdu = (att_pdu_t *)bearer->client_send_buffer;
        // bearer->send_mtu = send_mtu;
        // bearer->receive_mtu = receive_mtu;
        // bearer->mtu = ATT_MTU_DEFAULT;
        // bearer->server_state = ATT_SERVER_OPENED;
        // bearer->client_state = ATT_SERVER_OPENED;
        // // 发送MTU Exxhange req
        // send_pdu->Attribute_Opcode = ATT_EXCHANGE_MTU_REQ_OPCODE;
        // send_pdu->parameters.exchange_mtu_req.Client_Rx_MTU = send_mtu > receive_mtu ? receive_mtu : send_mtu;
        // bearer->client_l2cap_req_node.id = L2CAP_REQ_SEND;
        // bearer->client_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
        // bearer->client_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
        // bearer->client_l2cap_req_node.param.send.len = sizeof(send_pdu->Attribute_Opcode) + sizeof(send_pdu->parameters.exchange_mtu_req);
        // bearer->client_l2cap_req_node.cb = NULL;
        // bearer->client_l2cap_req_node.original_param = NULL;
        // bearer->client_state = ATT_CLIENT_STATE_TRANSACTION_ONGOING;
        // l2cap_req(&bearer->client_l2cap_req_node);
    }
    else {
        bearer->mtu = send_mtu > receive_mtu ? receive_mtu : send_mtu;
        bearer->server_state = ATT_SERVER_OPENED;
        bearer->client_state = ATT_SERVER_OPENED;
        att_try_to_process_next_req(bearer);
    }
}

void att_l2cap_channel_received_cb(void *original_param, uint8_t *data, uint16_t data_len)
{
    att_bearer_t *bearer = original_param;
    att_pdu_t *received_pdu = (att_pdu_t *)data;
    uint16_t received_pdu_len = data_len;

    DBG_IPRINTF("att_l2cap_channel_received_cb: Attribute_Opcode=0x%x\n", received_pdu->Attribute_Opcode);
    if(received_pdu->Attribute_Opcode == ATT_EXCHANGE_MTU_RSP_OPCODE) {
        att_connection_resource_t *resource = NULL;
        // 取这几个mtu最小的那个
        bearer->mtu = bearer->send_mtu > bearer->receive_mtu ? bearer->send_mtu : bearer->receive_mtu;
        bearer->mtu = bearer->mtu > received_pdu->parameters.exchange_mtu_rsp.Server_Rx_MTU
            ? received_pdu->parameters.exchange_mtu_rsp.Server_Rx_MTU : bearer->mtu;
        bearer->client_state = ATT_CLIENT_OPENED;
        resource = att_connection_resource_get_by_bearer(bearer);
        att_context.evt_param.opened.gap_handle = resource->gap_handle;
        att_call_evt_handler(ATT_EVT_OPENED, &att_context.evt_param);
        att_try_to_process_next_req(bearer);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_BY_GROUP_TYPE_REQ_OPCODE) {
        uint16_t send_pdu_len = 0;
        att_pdu_t *send_pdu = (att_pdu_t *)bearer->server_send_buffer;
        if((received_pdu_len - sizeof(received_pdu->Attribute_Opcode) 
            - sizeof(received_pdu->parameters.read_by_group_type_req.Starting_Handle)
            - sizeof(received_pdu->parameters.read_by_group_type_req.Ending_Handle)) == 2) {
            att_read_by_group_type_rsp_parameter_tuple_t *tuple = send_pdu->parameters.read_by_group_type_rsp.tuple;
            uint16_t Starting_Handle = received_pdu->parameters.read_by_group_type_req.Starting_Handle;
            uint8_t tuples_len = 0;
            uint16_t group_start = 0;
            uint16_t group_end = 0;
            att_attribute_t *attribute = NULL;
            uint16_t attribute_value_len = 0;
            uint8_t *attribute_value = NULL;
            for(;;) {
                if(att_attribute_find_by_group_type(Starting_Handle
                    , received_pdu->parameters.read_by_group_type_req.Ending_Handle
                    , *(uuid16_t *)received_pdu->parameters.read_by_group_type_req.Attribute_Group_Type
                    , &group_start, &group_end)) {

                    // If the attribute value is longer than (ATT_MTU - 6) or 251 octets, whichever is smaller, then
                    // the first (ATT_MTU - 6) or 251 octets shall be included in this response.
                    attribute = att_attribute_get(group_start);
                    attribute_value_len = attribute->value_len;
                    attribute_value = attribute->value;
                    if((attribute_value_len > 251)) {
                        attribute_value_len = 251;
                    }
                    if(attribute_value_len > (bearer->mtu - 6)) {
                        attribute_value_len = (bearer->mtu - 6);
                    }
                    // Attribute Data List 4 to (ATT_MTU- 2)
                    // The maximum length of an Attribute Data is 255 octets, bounded by the Length
                    // parameter that is one octet.
                    if(((tuples_len + sizeof(tuple->Attribute_Handle) + sizeof(tuple->End_Group_Handle) + attribute_value_len) > (bearer->mtu - 2)) 
                        || ((tuples_len + sizeof(tuple->Attribute_Handle) + sizeof(tuple->End_Group_Handle) + attribute_value_len) > 255)) {
                        break;
                    }
                    else {
                        // TODO: permissions checkout
                        tuple->Attribute_Handle = group_start;
                        tuples_len += sizeof(tuple->Attribute_Handle);
                        tuple->End_Group_Handle = group_end;
                        tuples_len += sizeof(tuple->End_Group_Handle);
                        memcpy(tuple->Attribute_Value, attribute_value, attribute_value_len);
                        tuples_len += attribute_value_len;
                        if((tuple->End_Group_Handle != received_pdu->parameters.read_by_group_type_req.Ending_Handle)
                            && (tuple->End_Group_Handle != ATT_ATTRIBUTE_HANDLE_MAX)) {
                            Starting_Handle = tuple->End_Group_Handle + 1;
                            tuple = (att_read_by_group_type_rsp_parameter_tuple_t *)((uint8_t *)tuple + sizeof(tuple->Attribute_Handle) + sizeof(tuple->End_Group_Handle) + attribute_value_len);
                        }
                        else {
                            break;
                        }
                    }
                } 
                else {
                    break;
                }
            }
            if(tuples_len) {
                send_pdu->Attribute_Opcode = ATT_READ_BY_GROUP_TYPE_RSP_OPCODE;
                send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                send_pdu->parameters.read_by_group_type_rsp.Length = sizeof(tuple->Attribute_Handle) + sizeof(tuple->End_Group_Handle) + attribute_value_len;
                send_pdu_len += sizeof(send_pdu->parameters.read_by_group_type_rsp.Length);
                send_pdu_len += tuples_len;
            }
            else {
                send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
                send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_READ_BY_GROUP_TYPE_REQ_OPCODE;
                send_pdu->parameters.error_rsp.Attribute_Handle_In_Error = Starting_Handle;
                send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND;
                send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
            }
            // send att pdu
            bearer->server_l2cap_req_node.id = L2CAP_REQ_SEND;
            bearer->server_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
            bearer->server_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
            bearer->server_l2cap_req_node.param.send.len = send_pdu_len;
            bearer->server_l2cap_req_node.cb = NULL;
            bearer->server_l2cap_req_node.original_param = NULL;
            l2cap_req(&bearer->server_l2cap_req_node);
        }
        else {
            // TODO: send error
            DBG_EPRINTF("att_server_fsm: sizeof(Attribute_Group_Typed) != 2 is not supported!!!\n");
        }
    }
    else if(received_pdu->Attribute_Opcode == ATT_WRITE_REQ_OPCODE) {
        uint16_t send_pdu_len = 0;
        att_pdu_t *send_pdu = (att_pdu_t *)bearer->server_send_buffer;
        uint16_t Attribute_Handle = received_pdu->parameters.write_req.Attribute_Handle;
        uint16_t src_attribute_value_len =  received_pdu_len - sizeof(received_pdu->Attribute_Opcode) - sizeof(received_pdu->parameters.write_req.Attribute_Handle);
        att_attribute_t *attribute = NULL;
        uint8_t Error_Code = 0x0;
        attribute = att_attribute_get(Attribute_Handle);
        if(attribute) {
            if((attribute->max_variable_len && (src_attribute_value_len <= attribute->max_variable_len))
                || (!attribute->max_variable_len && (src_attribute_value_len <= attribute->value_len))) {
                // TODO:其他error的判断
                attribute->value_len = src_attribute_value_len;
                memcpy(attribute->value, received_pdu->parameters.write_req.Attribute_Value, src_attribute_value_len);
                if(attribute->updated_cb) {
                    att_connection_resource_t *resource = att_connection_resource_get_by_bearer(bearer);
                    attribute->updated_cb(resource->gap_handle, Attribute_Handle, attribute->value, attribute->value_len, attribute->original_param, false);
                }
            }
            else {
                // Invalid Attribute Value Length
                Error_Code = ATT_ERR_CODE_INVALID_ATTRIBUTE_VALUE_LENGTH;
            }
        }
        else {
            Error_Code = ATT_ERR_CODE_INVALID_HANDLE;
        }
        if(!Error_Code) {
            send_pdu->Attribute_Opcode = ATT_WRITE_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.write_rsp.Attribute_Handle = Attribute_Handle;
            send_pdu_len += sizeof(send_pdu->parameters.write_rsp);
        }
        else {
            send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_WRITE_RSP_OPCODE;
            send_pdu->parameters.error_rsp.Attribute_Handle_In_Error = Attribute_Handle;
            send_pdu->parameters.error_rsp.Error_Code = Error_Code;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        // send att pdu
        bearer->server_l2cap_req_node.id = L2CAP_REQ_SEND;
        bearer->server_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
        bearer->server_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
        bearer->server_l2cap_req_node.param.send.len = send_pdu_len;
        bearer->server_l2cap_req_node.cb = NULL;
        bearer->server_l2cap_req_node.original_param = NULL;
        l2cap_req(&bearer->server_l2cap_req_node);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_BY_TYPE_REQ_OPCODE) {
        uint16_t send_pdu_len = 0;
        att_pdu_t *send_pdu = (att_pdu_t *)bearer->server_send_buffer;
        if((received_pdu_len - sizeof(received_pdu->Attribute_Opcode)
            - sizeof(received_pdu->parameters.read_by_type_req.Starting_Handle)
            - sizeof(received_pdu->parameters.read_by_type_req.Ending_Handle)) == 2) {
            att_read_by_type_rsp_parameter_tuple_t *tuple = send_pdu->parameters.read_by_type_rsp.tuple;
            uint16_t Starting_Handle = received_pdu->parameters.read_by_type_req.Starting_Handle;
            uint8_t tuples_len = 0;
            uint16_t Attribute_Handle = 0;
            att_attribute_t *attribute = NULL;
            uint16_t attribute_value_len = 0;
            uint8_t *attribute_value = NULL;
            for(;;) {
                if(att_attribute_find_by_type(Starting_Handle
                    , received_pdu->parameters.read_by_type_req.Ending_Handle
                    , *(uuid16_t *)received_pdu->parameters.read_by_type_req.Attribute_Type
                    , &Attribute_Handle)) {
                    
                    // If the attribute value is longer than (ATT_MTU - 4) or 253 octets, whichever is
                    // smaller, then the first (ATT_MTU - 4) or 253 octets shall be included in this response.
                    attribute = att_attribute_get(Attribute_Handle);
                    attribute_value_len = attribute->value_len;
                    attribute_value = attribute->value;
                    if((attribute_value_len > 253)) {
                        attribute_value_len = 253;
                    }
                    if(attribute_value_len > (bearer->mtu - 4)) {
                        attribute_value_len = (bearer->mtu - 4);
                    }
                    // Attribute Data List 2 to (ATT_MTU- 2)
                    // The maximum length of an attribute handle-value pair is 255 octets, bounded
                    // by the Length parameter that is one octet.
                    if(((tuples_len + sizeof(tuple->Attribute_Handle) + attribute_value_len) > (bearer->mtu - 2)) 
                        || ((tuples_len + sizeof(tuple->Attribute_Handle) + attribute_value_len) > 255)) {
                        break;
                    }
                    else {
                        // TODO: permissions checkout
                        tuple->Attribute_Handle = Attribute_Handle;
                        tuples_len += sizeof(tuple->Attribute_Handle);
                        memcpy(tuple->Attribute_Value, attribute_value, attribute_value_len);
                        tuples_len += attribute_value_len;
                        if((tuple->Attribute_Handle != received_pdu->parameters.read_by_type_req.Ending_Handle)
                            && (tuple->Attribute_Handle != ATT_ATTRIBUTE_HANDLE_MAX)) {
                            Starting_Handle = tuple->Attribute_Handle + 1;
                            tuple = (att_read_by_type_rsp_parameter_tuple_t *)((uint8_t *)tuple + sizeof(tuple->Attribute_Handle) + attribute_value_len);
                        }
                        else {
                            break;
                        }
                    }
                }
                else {
                    break;
                }
            }
            if(tuples_len) {
                send_pdu->Attribute_Opcode = ATT_READ_BY_TYPE_RSP_OPCODE;
                send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                send_pdu->parameters.read_by_type_rsp.Length = sizeof(tuple->Attribute_Handle) + attribute_value_len;
                send_pdu_len += sizeof(send_pdu->parameters.read_by_type_rsp.Length);
                send_pdu_len += tuples_len;
            }
            else {
                send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
                send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
                send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_READ_BY_TYPE_REQ_OPCODE;
                send_pdu->parameters.error_rsp.Attribute_Handle_In_Error = Starting_Handle;
                send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND;
                send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
            }
            // send att pdu
            bearer->server_l2cap_req_node.id = L2CAP_REQ_SEND;
            bearer->server_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
            bearer->server_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
            bearer->server_l2cap_req_node.param.send.len = send_pdu_len;
            bearer->server_l2cap_req_node.cb = NULL;
            bearer->server_l2cap_req_node.original_param = NULL;
            l2cap_req(&bearer->server_l2cap_req_node);
        }
        else {
            // TODO: send error
            DBG_EPRINTF("att_server_fsm: sizeof(Attribute_Type) != 2 is not supported!!!\n");
        }
    }
    else if(received_pdu->Attribute_Opcode == ATT_FIND_INFORMATION_REQ_OPCODE) {
        uint16_t send_pdu_len = 0;
        att_pdu_t *send_pdu = (att_pdu_t *)bearer->server_send_buffer;
        att_find_information_rsp_parameter_tuple_t *tuple = send_pdu->parameters.find_information_rsp.tuple;
        uint16_t Starting_Handle = received_pdu->parameters.find_information_req.Starting_Handle;
        uint8_t tuples_len = 0;
        uint16_t Attribute_Handle = 0;
        for(;;) {
            if(att_attribute_find(Starting_Handle
                , received_pdu->parameters.find_information_req.Ending_Handle
                , &Attribute_Handle)) {
                
                if((tuples_len + sizeof(tuple->Format1)) > (bearer->mtu - 2)) {
                    break;
                }
                else {
                    tuple->Format1.Handle = Attribute_Handle;
                    tuple->Format1.uuid16 = att_attribute_type_get(tuple->Format1.Handle);
                    tuples_len += sizeof(tuple->Format1);
                    if((tuple->Format1.Handle != received_pdu->parameters.find_information_req.Ending_Handle)
                        && (tuple->Format1.Handle != ATT_ATTRIBUTE_HANDLE_MAX)) {
                        Starting_Handle = tuple->Format1.Handle + 1;
                        tuple = (att_find_information_rsp_parameter_tuple_t *)((uint8_t *)tuple + sizeof(tuple->Format1));
                        DBG_IPRINTF("tuple=0x%x\n", tuple);
                    }
                    else {
                        break;
                    }
                }
            }
            else {
                break;
            }
        }
        if(tuples_len) {
            send_pdu->Attribute_Opcode = ATT_FIND_INFORMATION_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.find_information_rsp.Format = 1;
            send_pdu_len += sizeof(send_pdu->parameters.find_information_rsp.Format);
            send_pdu_len += tuples_len;
        }
        else {
            send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_FIND_INFORMATION_REQ_OPCODE;
            send_pdu->parameters.error_rsp.Attribute_Handle_In_Error = Starting_Handle;
            send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        // send att pdu
        bearer->server_l2cap_req_node.id = L2CAP_REQ_SEND;
        bearer->server_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
        bearer->server_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
        bearer->server_l2cap_req_node.param.send.len = send_pdu_len;
        bearer->server_l2cap_req_node.cb = NULL;
        bearer->server_l2cap_req_node.original_param = NULL;
        l2cap_req(&bearer->server_l2cap_req_node);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_REQ_OPCODE) {
        uint16_t send_pdu_len = 0;
        att_pdu_t *send_pdu = (att_pdu_t *)bearer->server_send_buffer;
        att_read_rsp_parameter_t *att_read_rsp = &send_pdu->parameters.att_read_rsp;
        uint16_t Attribute_Handle = received_pdu->parameters.att_read_req.Attribute_Handle;
        att_attribute_t *attribute = NULL;
        uint16_t attribute_value_len = 0;
        uint8_t *attribute_value = NULL;
        // TODO: permissions checkout
        attribute = att_attribute_get(Attribute_Handle);
        attribute_value_len = attribute->value_len;
        attribute_value = attribute->value;
        DBG_IPRINTF("Attribute_Handle=0x%x attribute_value_len=0x%x\n", Attribute_Handle, attribute_value_len);
        if(attribute_value_len > (bearer->mtu - 1)) {
            attribute_value_len = bearer->mtu - 1;
        }
        if(attribute_value_len) {
            send_pdu->Attribute_Opcode = ATT_READ_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            memcpy(att_read_rsp->Attribute_Value, attribute_value, attribute_value_len);
            send_pdu_len += attribute_value_len;
        }
        else {
            send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_READ_REQ_OPCODE;
            send_pdu->parameters.error_rsp.Attribute_Handle_In_Error = Attribute_Handle;
            send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_INVALID_HANDLE;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        // send att pdu
        bearer->server_l2cap_req_node.id = L2CAP_REQ_SEND;
        bearer->server_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
        bearer->server_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
        bearer->server_l2cap_req_node.param.send.len = send_pdu_len;
        bearer->server_l2cap_req_node.cb = NULL;
        bearer->server_l2cap_req_node.original_param = NULL;
        l2cap_req(&bearer->server_l2cap_req_node);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_BLOB_REQ_OPCODE) {
        uint16_t send_pdu_len = 0;
        att_pdu_t *send_pdu = (att_pdu_t *)bearer->server_send_buffer;
        att_read_blob_rsp_parameter_t *att_read_blob_rsp = &send_pdu->parameters.att_read_blob_rsp;
        att_read_blob_req_parameter_t *att_read_blob_req = &received_pdu->parameters.att_read_blob_req;
        att_attribute_t *attribute = NULL;
        uint16_t attribute_value_len = 0;
        uint8_t *attribute_value = NULL;
        // TODO: permissions checkout
        attribute = att_attribute_get(att_read_blob_req->Attribute_Handle);
        attribute_value_len = attribute->value_len;
        attribute_value = attribute->value;
        // If the attribute value is longer than (Value Offset + ATT_MTU-1) then (ATT_MTU-1) octets from 
        // Value Offset shall be included in this response.
        if(attribute_value_len > (att_read_blob_req->Value_Offset + bearer->mtu - 1)) {
            attribute_value_len = bearer->mtu - 1;
        }
        else {
            attribute_value_len -= att_read_blob_req->Value_Offset;
        }
        if(attribute_value_len) {
            send_pdu->Attribute_Opcode = ATT_READ_BLOB_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            memcpy(att_read_blob_rsp->Part_Attribute_Value, attribute_value + att_read_blob_req->Value_Offset, attribute_value_len);
            send_pdu_len += attribute_value_len;
        }
        else {
            send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_READ_BLOB_REQ_OPCODE;
            send_pdu->parameters.error_rsp.Attribute_Handle_In_Error = att_read_blob_req->Attribute_Handle;
            send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_INVALID_HANDLE;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        // send att pdu
        bearer->server_l2cap_req_node.id = L2CAP_REQ_SEND;
        bearer->server_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
        bearer->server_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
        bearer->server_l2cap_req_node.param.send.len = send_pdu_len;
        bearer->server_l2cap_req_node.cb = NULL;
        bearer->server_l2cap_req_node.original_param = NULL;
        l2cap_req(&bearer->server_l2cap_req_node);
    }
    else if(received_pdu->Attribute_Opcode == ATT_FIND_BY_TYPE_VALUE_REQ_OPCODE) {
        uint16_t send_pdu_len = 0;
        att_pdu_t *send_pdu = (att_pdu_t *)bearer->server_send_buffer;
        att_find_by_type_value_rsp_parameter_tuple_t *tuple = send_pdu->parameters.find_by_type_value_rsp.tuple;
        uint16_t Starting_Handle = received_pdu->parameters.find_by_type_value_req.Starting_Handle;
        uint16_t src_attribute_value_len =  (received_pdu_len - sizeof(received_pdu->Attribute_Opcode)
                                            - sizeof(received_pdu->parameters.find_by_type_value_req.Starting_Handle)
                                            - sizeof(received_pdu->parameters.find_by_type_value_req.Ending_Handle)
                                            - sizeof(received_pdu->parameters.find_by_type_value_req.Attribute_Type));
        uint8_t tuples_len = 0;
        uint16_t Attribute_Handle = 0;
        uint16_t attribute_value_len = 0;
        att_attribute_t *attribute = NULL;
        uint8_t *attribute_value = NULL;
        uint16_t Group_End_Handle = 0;
        for(;;) {
            if(att_attribute_find_by_type(Starting_Handle
                , received_pdu->parameters.find_by_type_value_req.Ending_Handle
                , received_pdu->parameters.find_by_type_value_req.Attribute_Type
                , &Attribute_Handle)) {
                attribute = att_attribute_get(Attribute_Handle);
                attribute_value_len = attribute->value_len;
                attribute_value = attribute->value;
                if((attribute_value_len == src_attribute_value_len) 
                    && !memcmp(received_pdu->parameters.find_by_type_value_req.Attribute_Value, attribute_value, attribute_value_len)) {
                    if((tuples_len + sizeof(*tuple)) > (bearer->mtu - 1)) {
                        break;
                    }
                    else {
                        tuple->Found_Attribute_Handle = Attribute_Handle;
                        if(att_attribute_group_end_get(Attribute_Handle, &Group_End_Handle)) {
                            tuple->Group_End_Handle = Group_End_Handle;
                        }
                        else {
                            tuple->Group_End_Handle = Attribute_Handle;
                        }
                        tuples_len += sizeof(*tuple);
                        if((tuple->Group_End_Handle < received_pdu->parameters.find_by_type_value_req.Ending_Handle)
                            && (tuple->Group_End_Handle != ATT_ATTRIBUTE_HANDLE_MAX)) {
                            Starting_Handle = tuple->Group_End_Handle + 1;
                            tuple = (att_find_by_type_value_rsp_parameter_tuple_t *)((uint8_t *)tuple + sizeof(*tuple));
                        }
                        else {
                            break;
                        }
                    }
                }
                else {
                    if((Attribute_Handle < received_pdu->parameters.find_by_type_value_req.Ending_Handle)
                        && (Attribute_Handle != ATT_ATTRIBUTE_HANDLE_MAX)) {
                        Starting_Handle = Attribute_Handle + 1;
                    }
                    else {
                        break;
                    }
                }
            }
            else {
                break;
            }
        }
        if(tuples_len) {
            send_pdu->Attribute_Opcode = ATT_FIND_BY_TYPE_VALUE_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu_len += tuples_len;
        }
        else {
            send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_READ_BY_TYPE_REQ_OPCODE;
            send_pdu->parameters.error_rsp.Attribute_Handle_In_Error = Starting_Handle;
            send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        // send att pdu
        bearer->server_l2cap_req_node.id = L2CAP_REQ_SEND;
        bearer->server_l2cap_req_node.param.send.channel_handle = bearer->channel_handle;
        bearer->server_l2cap_req_node.param.send.data = (uint8_t *)send_pdu;
        bearer->server_l2cap_req_node.param.send.len = send_pdu_len;
        bearer->server_l2cap_req_node.cb = NULL;
        bearer->server_l2cap_req_node.original_param = NULL;
        l2cap_req(&bearer->server_l2cap_req_node);
    }
    else if(received_pdu->Attribute_Opcode == ATT_HANDLE_VALUE_CFM_OPCODE) {
        att_connection_resource_t *resource = att_connection_resource_get_by_bearer(bearer);
        att_context.req_result.id = ATT_REQ_HANDLE_VALUE_IND;
        att_context.req_result.param.handle_value_ind.gap_handle = resource->gap_handle;
        att_context.req_result.param.handle_value_ind.att_pdu = received_pdu;
        att_context.req_result.param.handle_value_ind.pdu_len = received_pdu_len;
        att_context.req_result.status = ATT_REQ_STATUS_SUCCEEDED;
        att_req_completed(bearer, &att_context.req_result);
    }
    else if((received_pdu->Attribute_Opcode == ATT_READ_BY_GROUP_TYPE_RSP_OPCODE) || ((received_pdu->Attribute_Opcode == ATT_ERROR_RSP_OPCODE) && (received_pdu->parameters.error_rsp.Request_Opcode_In_Error == ATT_READ_BY_GROUP_TYPE_REQ_OPCODE))) {
        att_connection_resource_t *resource = att_connection_resource_get_by_bearer(bearer);
        att_context.req_result.param.read_by_group_type_req.gap_handle = resource->gap_handle;
        att_context.req_result.param.read_by_group_type_req.att_pdu = received_pdu;
        att_context.req_result.param.read_by_group_type_req.pdu_len = received_pdu_len;
        att_context.req_result.status = ATT_REQ_STATUS_SUCCEEDED;
        att_req_completed(bearer, &att_context.req_result);
    }
    else if((received_pdu->Attribute_Opcode == ATT_READ_BY_TYPE_RSP_OPCODE) || ((received_pdu->Attribute_Opcode == ATT_ERROR_RSP_OPCODE) && (received_pdu->parameters.error_rsp.Request_Opcode_In_Error == ATT_READ_BY_TYPE_REQ_OPCODE))) {
        att_connection_resource_t *resource = att_connection_resource_get_by_bearer(bearer);
        att_context.req_result.param.read_by_type_req.gap_handle = resource->gap_handle;
        att_context.req_result.param.read_by_type_req.att_pdu = received_pdu;
        att_context.req_result.param.read_by_type_req.pdu_len = received_pdu_len;
        att_context.req_result.status = ATT_REQ_STATUS_SUCCEEDED;
        DBG_IPRINTF("ATT_REQ_READ_BY_TYPE_REQ Attribute_Opcode=0x%x\n", received_pdu->Attribute_Opcode);
        att_req_completed(bearer, &att_context.req_result);
    }
    else if((received_pdu->Attribute_Opcode == ATT_READ_RSP_OPCODE) || ((received_pdu->Attribute_Opcode == ATT_ERROR_RSP_OPCODE) && (received_pdu->parameters.error_rsp.Request_Opcode_In_Error == ATT_READ_REQ_OPCODE))) {
        att_connection_resource_t *resource = att_connection_resource_get_by_bearer(bearer);
        att_context.req_result.param.read_req.gap_handle = resource->gap_handle;
        att_context.req_result.param.read_req.att_pdu = received_pdu;
        att_context.req_result.param.read_req.pdu_len = received_pdu_len;
        att_context.req_result.status = ATT_REQ_STATUS_SUCCEEDED;
        att_req_completed(bearer, &att_context.req_result);
    }
    else if((received_pdu->Attribute_Opcode == ATT_FIND_INFORMATION_RSP_OPCODE)|| ((received_pdu->Attribute_Opcode == ATT_ERROR_RSP_OPCODE) && (received_pdu->parameters.error_rsp.Request_Opcode_In_Error == ATT_FIND_INFORMATION_REQ_OPCODE))) {
        att_connection_resource_t *resource = att_connection_resource_get_by_bearer(bearer);
        att_context.req_result.param.find_information_req.gap_handle = resource->gap_handle;
        att_context.req_result.param.find_information_req.att_pdu = received_pdu;
        att_context.req_result.param.find_information_req.pdu_len = received_pdu_len;
        att_context.req_result.status = ATT_REQ_STATUS_SUCCEEDED;
        att_req_completed(bearer, &att_context.req_result);
    }
}

// =====================================================
// 通用的函数
// =====================================================
void att_call_evt_handler(att_evt_id_t evt_id, void *param)
{
    node_t *node_tmp = att_context.evt_handler_list;
    att_evt_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (att_evt_handler_node_t *)node_tmp;
        handler_node->handle(evt_id, param, handler_node->original_param);
        node_tmp = node_tmp->next;
    }
}


