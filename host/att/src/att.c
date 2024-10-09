#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "port_ui.h"
#include "list_ui.h"
#include "att_internal.h"

att_context_t *att_contexts[ATT_MAX_NUM] = {0};
node_t *att_notification_internal_list = NULL;
node_t *att_notification_list = NULL;
att_bearer_t *selected_bearer = NULL;  // 用于发送上层包bearer

static void att_try_to_call_next_can_sand_notification(att_bearer_t *bearer);
static void att_try_to_process_next_msg(att_context_t *context);
static void att_server_state_idle_ind_pdu_received(att_bearer_t *bearer, att_server_ind_pdu_received_t *att_server_ind_param);
static void att_server_state_transaction_ongoing_ind_can_send_now(att_bearer_t *bearer, att_server_ind_can_send_now_param_t *att_server_ind_param);

fsm_table_t att_server_fsm_table[] = {
    {ATT_SERVER_STATE_IDLE, ATT_SERVER_IND_PDU_RECEIVED, (void *)att_server_state_idle_ind_pdu_received},
    {ATT_SERVER_STATE_TRANSACTION_ONGOING, ATT_SERVER_IND_CAN_SEND_NOW, (void *)att_server_state_transaction_ongoing_ind_can_send_now},
};

static uint8_t att_handle_alloc(att_context_t *context, uint8_t *att_context_handle)
{
    uint8_t i = 0;

    if(context && att_context_handle) {
        for(i = 0; i < ATT_MAX_NUM; i++) {
            if(att_contexts[i] == context) {
                DBG_EPRINTF("context=0x%x already created!!!\n", context);
                return false;
            }
        }
        for(i = 0; i < ATT_MAX_NUM; i++) {
            if(!att_contexts[i]) {
                att_contexts[i] = context;
                att_context_handle[0] = i;
                return true;
            }
        }
    }
    DBG_EPRINTF("att_handle_alloc failed!!! context=0x%x\n", context);
    return false;
}

#if 0
static void att_handle_free(uint8_t att_context_handle)
{
    if((att_context_handle < ATT_MAX_NUM) && (att_contexts[att_context_handle])) {
        att_contexts[att_context_handle] = NULL;
    }
    else {
        DBG_EPRINTF("att_context_handle=0x%x ATT_MAX_NUM=0x%x att_context=0x%x\n", att_context_handle, ATT_MAX_NUM, att_contexts[att_context_handle]);
    }
}
#endif

att_context_t *att_context_get(uint8_t att_context_handle)
{
    if((att_context_handle < ATT_MAX_NUM) && att_contexts[att_context_handle]) {
        return att_contexts[att_context_handle];
    }
    DBG_EPRINTF("att_context_handle=0x%x does not exist!!!\n", att_context_handle);
    return NULL;
}

static att_context_t *att_context_get_by_bearer(att_bearer_t *bearer)
{
    uint8_t i = 0;
    uint8_t j = 0;

    if(bearer) {
        for(i = 0; i < ATT_MAX_NUM; i++) {
            if(att_contexts[i]) {
                if(&att_contexts[i]->att_bearer == bearer) {
                    return att_contexts[i];
                }
                for(j = 0; j < EATT_BEARER_NUM; j++) {
                    if(&att_contexts[i]->eatt_bearers[j] == bearer) {
                        return att_contexts[i];
                    }
                }
            }
        }
    }
    DBG_EPRINTF("context does not exist!!! bearer=0x%x\n", bearer);
    return false;
}

#if 0
static uint8_t att_handle_get(att_context_t *context, uint8_t *att_context_handle)
{
    uint8_t i = 0;

    if(context && att_context_handle) {
        for(i = 0; i < ATT_MAX_NUM; i++) {
            if(att_contexts[i] == context) {
                att_context_handle[0] = i;
                return true;
            }
        }
    }
    DBG_EPRINTF("context=0x%x does not exist!!!\n", context);
    return false;
}
#endif

static void att_pdu_send(att_bearer_t *bearer, att_pdu_t *pdu, uint16_t pdu_len)
{
    if(bearer->send_ready && !bearer->notification_in_process && pdu && pdu_len) {
        bearer->send_ready = false;
        l2cap_packet_send(&bearer->channel, (uint8_t *)pdu, pdu_len);
    }
    else {
        DBG_EPRINTF("send_ready=0x%x notification_in_process=0x%x pdu=0x%x pdu_len=0x%x\n", bearer->send_ready, bearer->notification_in_process, pdu, pdu_len);
    }
}

static void att_l2cap_sent_cb(void *param)
{
    att_bearer_t *bearer = param;

    bearer->send_ready = true;
    att_try_to_call_next_can_sand_notification(bearer);
}

static void att_l2cap_received_cb(void *param, uint8_t *channel_data, uint16_t data_len)
{
    att_bearer_t *bearer = param;
    att_pdu_t *att_pdu = (att_pdu_t *)channel_data;

    switch (att_pdu->Attribute_Opcode) {
        // client pdu
        case ATT_EXCHANGE_MTU_REQ_OPCODE:
        case ATT_FIND_INFORMATION_REQ_OPCODE:
        case ATT_FIND_BY_TYPE_VALUE_REQ_OPCODE:
        case ATT_READ_BY_TYPE_REQ_OPCODE:
        case ATT_READ_REQ_OPCODE:
        case ATT_READ_BLOB_REQ_OPCODE:
        case ATT_READ_MULTIPLE_REQ_OPCODE:
        case ATT_READ_BY_GROUP_TYPE_REQ_OPCODE:
        case ATT_WRITE_REQ_OPCODE:
        case ATT_PREPARE_WRITE_REQ_OPCODE:
        case ATT_EXECUTE_WRITE_REQ_OPCODE:
        case ATT_READ_MULTIPLE_VARIABLE_REQ_OPCODE:
        case ATT_WRITE_CMD_OPCODE:
        case ATT_SIGNED_WRITE_CMD_OPCODE:{
            bearer->server_ind_param.pdu_received.att_pdu = att_pdu;
            bearer->server_ind_param.pdu_received.att_pdu_len = data_len;
            fsm_indication(&bearer->server_fsm, ATT_SERVER_IND_PDU_RECEIVED, &bearer->server_ind_param.pdu_received);
            break;
        }
        case ATT_HANDLE_VALUE_CFM_OPCODE:{
            att_context_t *context = att_context_get_by_bearer(bearer);
            if((context->msg_in_process->id == ATT_MSG_SERVER_INDICATION) && context->msg_in_process->cb) {
                void *params[1] = {0};
                // ATT_MSG_SERVER_INDICATION处理完成
                context->msg_result.server_indication.status = ATT_MSG_STATUS_SUCCEEDED;
                params[0] = context;
                port_async_call_func(att_msg_process_finished, 1, params);
            }
            else {
                DBG_WPRINTF("An incorrect CFM packet was received!!!\n");
            }
            break;
        }
        // server pdu
        default:
            break;
    }

}

static void att_can_send_async_cb(void **params)
{
    att_bearer_t *bearer = params[0];
    att_can_send_notification_node_t *notification_node = bearer->notification_in_process;

    bearer->notification_in_process = NULL;
    notification_node->cb(notification_node->param);
    att_try_to_call_next_can_sand_notification(bearer);
}

static void att_try_to_call_next_can_sand_notification(att_bearer_t *bearer)
{
    att_can_send_notification_node_t *notification_node = NULL;

    DBG_IPRINTF("att_try_to_call_next_can_sand_notification start\n");
    notification_node = (att_can_send_notification_node_t *)bearer->can_send_notification_list;
    while(notification_node) {
        if(bearer->send_ready && !bearer->notification_in_process) {
            DBG_IPRINTF("send_ready=0x%x notification_in_process=0x%x\n", bearer->send_ready, bearer->notification_in_process);
            break;
        }
        notification_node = (att_can_send_notification_node_t *)notification_node->next;
    }
    if(notification_node && notification_node->cb) {
        remove_node_form_list(&bearer->can_send_notification_list, (node_t *)notification_node);
        bearer->notification_in_process = notification_node;
        // Asynchronous call required
        DBG_IPRINTF("att_can_send_internal_async_cb\r\n");
        port_async_call_func(att_can_send_async_cb, 1, (void **)&bearer);
    }
}

static void att_can_send_notification_add(att_bearer_t *bearer, att_can_send_notification_node_t *notification_node)
{
    if(!add_node_to_tail(&bearer->can_send_notification_list, (node_t *)notification_node)) {
        DBG_WPRINTF("att_can_send_notification_add: add_node_to_tail failed!!! cb=0x%x\n", notification_node->cb);
    }
    att_try_to_call_next_can_sand_notification(bearer);
}

static void att_server_can_send_notification_cb(void *param)
{
    att_bearer_t *bearer = param;

    DBG_IPRINTF("att_server_can_send_notification_cb\n");
    fsm_indication(&bearer->server_fsm, ATT_SERVER_IND_CAN_SEND_NOW, &bearer->server_ind_param.l2cap_can_send_now);
}

static void att_server_state_idle_ind_pdu_received(att_bearer_t *bearer, att_server_ind_pdu_received_t *att_server_ind_param)
{
    DBG_IPRINTF("att_server_state_idle_ind_pdu_received\n");
    if(att_server_ind_param->att_pdu->Attribute_Opcode == ATT_WRITE_CMD_OPCODE) {

    }
    else if(att_server_ind_param->att_pdu->Attribute_Opcode == ATT_SIGNED_WRITE_CMD_OPCODE) {
        
    }
    else {
        fsm_state_change(&bearer->server_fsm, ATT_SERVER_STATE_TRANSACTION_ONGOING);
        bearer->server_ind_param.l2cap_can_send_now.receive_pdu = att_server_ind_param->att_pdu;
        bearer->server_ind_param.l2cap_can_send_now.receive_pdu_len = att_server_ind_param->att_pdu_len;
        bearer->server_notification_node.cb = att_server_can_send_notification_cb;
        bearer->server_notification_node.param = bearer;
        att_can_send_notification_add(bearer, &bearer->server_notification_node);
    }
}

static void att_server_state_transaction_ongoing_ind_can_send_now(att_bearer_t *bearer, att_server_ind_can_send_now_param_t *att_server_ind_param)
{
    att_context_t *context = att_context_get_by_bearer(bearer);
    att_pdu_t *received_pdu = att_server_ind_param->receive_pdu;
    uint16_t received_pdu_len = att_server_ind_param->receive_pdu_len;
    att_pdu_t *send_pdu = (att_pdu_t *)bearer->send_buffer;
    uint16_t send_pdu_len = 0;
    uint16_t att_mtu = bearer->mtu ? bearer->mtu : ATT_MTU_DEFAULT;

    DBG_IPRINTF("Attribute_Opcode=0x%x\n", received_pdu->Attribute_Opcode);
    if(received_pdu->Attribute_Opcode == ATT_READ_BY_GROUP_TYPE_REQ_OPCODE) {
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
                if(att_db_attribute_find_by_group_type(&context->att_db_info, Starting_Handle
                    , received_pdu->parameters.read_by_group_type_req.Ending_Handle
                    , *(uuid16_t *)received_pdu->parameters.read_by_group_type_req.Attribute_Group_Type
                    , &group_start, &group_end)) {

                    // If the attribute value is longer than (ATT_MTU - 6) or 251 octets, whichever is smaller, then
                    // the first (ATT_MTU - 6) or 251 octets shall be included in this response.
                    attribute = att_db_attribute_get(&context->att_db_info, group_start);
                    attribute_value_len = attribute->value_len;
                    attribute_value = attribute->value;
                    if((attribute_value_len > 251)) {
                        attribute_value_len = 251;
                    }
                    if(attribute_value_len > (att_mtu - 6)) {
                        attribute_value_len = (att_mtu - 6);
                    }
                    // Attribute Data List 4 to (ATT_MTU- 2)
                    // The maximum length of an Attribute Data is 255 octets, bounded by the Length
                    // parameter that is one octet.
                    if(((tuples_len + sizeof(tuple->Attribute_Handle) + sizeof(tuple->End_Group_Handle) + attribute_value_len) > (att_mtu - 2)) 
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
                            && (tuple->End_Group_Handle != 0xFFFF)) {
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
            att_pdu_send(bearer, send_pdu, send_pdu_len);
        }
        else {
            // TODO: send error
            DBG_EPRINTF("att_server_fsm: sizeof(Attribute_Group_Typed) != 2 is not supported!!!\n");
        }
    }
    else if(received_pdu->Attribute_Opcode == ATT_WRITE_REQ_OPCODE) {
        uint16_t Attribute_Handle = received_pdu->parameters.write_req.Attribute_Handle;
        uint16_t src_attribute_value_len =  received_pdu_len - sizeof(received_pdu->Attribute_Opcode) - sizeof(received_pdu->parameters.write_req.Attribute_Handle);
        att_attribute_t *attribute = NULL;
        uint8_t Error_Code = 0x0;

        attribute = att_db_attribute_get(&context->att_db_info, Attribute_Handle);
        if(attribute) {
            if((attribute->max_variable_len && (src_attribute_value_len <= attribute->max_variable_len))
                || (!attribute->max_variable_len && (src_attribute_value_len <= attribute->value_len))) {
                // TODO:其他error的判断
                attribute->value_len = src_attribute_value_len;
                memcpy(attribute->value, received_pdu->parameters.write_req.Attribute_Value, src_attribute_value_len);
                if(attribute->written_cb) {
                    attribute->written_cb(Attribute_Handle, attribute->cb_param);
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
        att_pdu_send(bearer, send_pdu, send_pdu_len);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_BY_TYPE_REQ_OPCODE) {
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
                if(att_db_attribute_find_by_type(&context->att_db_info, Starting_Handle
                    , received_pdu->parameters.read_by_type_req.Ending_Handle
                    , *(uuid16_t *)received_pdu->parameters.read_by_type_req.Attribute_Type
                    , &Attribute_Handle)) {
                    
                    // If the attribute value is longer than (ATT_MTU - 4) or 253 octets, whichever is
                    // smaller, then the first (ATT_MTU - 4) or 253 octets shall be included in this response.
                    attribute = att_db_attribute_get(&context->att_db_info, Attribute_Handle);
                    attribute_value_len = attribute->value_len;
                    attribute_value = attribute->value;
                    if((attribute_value_len > 253)) {
                        attribute_value_len = 253;
                    }
                    if(attribute_value_len > (att_mtu - 4)) {
                        attribute_value_len = (att_mtu - 4);
                    }
                    // Attribute Data List 2 to (ATT_MTU- 2)
                    // The maximum length of an attribute handle-value pair is 255 octets, bounded
                    // by the Length parameter that is one octet.
                    if(((tuples_len + sizeof(tuple->Attribute_Handle) + attribute_value_len) > (att_mtu - 2)) 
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
                            && (tuple->Attribute_Handle != 0xFFFF)) {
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
            att_pdu_send(bearer, send_pdu, send_pdu_len);
        }
        else {
            // TODO: send error
            DBG_EPRINTF("att_server_fsm: sizeof(Attribute_Type) != 2 is not supported!!!\n");
        }
    }
    else if(received_pdu->Attribute_Opcode == ATT_FIND_INFORMATION_REQ_OPCODE) {
        att_find_information_rsp_parameter_tuple_t *tuple = send_pdu->parameters.find_information_rsp.tuple;
        uint16_t Starting_Handle = received_pdu->parameters.find_information_req.Starting_Handle;
        uint8_t tuples_len = 0;
        uint16_t Attribute_Handle = 0;

        for(;;) {
            if(att_db_attribute_find(&context->att_db_info, Starting_Handle
                , received_pdu->parameters.find_information_req.Ending_Handle
                , &Attribute_Handle)) {
                
                if((tuples_len + sizeof(tuple->Format1)) > (att_mtu - 2)) {
                    break;
                }
                else {
                    tuple->Format1.Handle = Attribute_Handle;
                    tuple->Format1.uuid16 = att_db_attribute_type_get(&context->att_db_info, tuple->Format1.Handle);
                    tuples_len += sizeof(tuple->Format1);
                    if((tuple->Format1.Handle != received_pdu->parameters.find_information_req.Ending_Handle)
                        && (tuple->Format1.Handle != 0xFFFF)) {
                        Starting_Handle = tuple->Format1.Handle + 1;
                        tuple = (att_find_information_rsp_parameter_tuple_t *)((uint8_t *)tuple + sizeof(tuple->Format1));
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
        att_pdu_send(bearer, send_pdu, send_pdu_len);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_REQ_OPCODE) {
        att_read_rsp_parameter_t *att_read_rsp = &send_pdu->parameters.att_read_rsp;
        uint16_t Attribute_Handle = received_pdu->parameters.att_read_req.Attribute_Handle;
        att_attribute_t *attribute = NULL;
        uint16_t attribute_value_len = 0;
        uint8_t *attribute_value = NULL;

        // TODO: permissions checkout
        attribute = att_db_attribute_get(&context->att_db_info, Attribute_Handle);
        attribute_value_len = attribute->value_len;
        attribute_value = attribute->value;
        DBG_IPRINTF("Attribute_Handle=0x%x attribute_value_len=0x%x\n", Attribute_Handle, attribute_value_len);
        if(attribute_value_len > (att_mtu - 1)) {
            attribute_value_len = att_mtu - 1;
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
        att_pdu_send(bearer, send_pdu, send_pdu_len);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_BLOB_REQ_OPCODE) {
        att_read_blob_rsp_parameter_t *att_read_blob_rsp = &send_pdu->parameters.att_read_blob_rsp;
        att_read_blob_req_parameter_t *att_read_blob_req = &received_pdu->parameters.att_read_blob_req;
        att_attribute_t *attribute = NULL;
        uint16_t attribute_value_len = 0;
        uint8_t *attribute_value = NULL;

        // TODO: permissions checkout
        attribute = att_db_attribute_get(&context->att_db_info, att_read_blob_req->Attribute_Handle);
        attribute_value_len = attribute->value_len;
        attribute_value = attribute->value;
        // If the attribute value is longer than (Value Offset + ATT_MTU-1) then (ATT_MTU-1) octets from 
        // Value Offset shall be included in this response.
        if(attribute_value_len > (att_read_blob_req->Value_Offset + att_mtu - 1)) {
            attribute_value_len = att_mtu - 1;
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
        att_pdu_send(bearer, send_pdu, send_pdu_len);
    }
    else if(received_pdu->Attribute_Opcode == ATT_FIND_BY_TYPE_VALUE_REQ_OPCODE) {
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
            if(att_db_attribute_find_by_type(&context->att_db_info, Starting_Handle
                , received_pdu->parameters.find_by_type_value_req.Ending_Handle
                , received_pdu->parameters.find_by_type_value_req.Attribute_Type
                , &Attribute_Handle)) {
                attribute = att_db_attribute_get(&context->att_db_info, Attribute_Handle);
                attribute_value_len = attribute->value_len;
                attribute_value = attribute->value;
                if((attribute_value_len == src_attribute_value_len) 
                    && !memcmp(received_pdu->parameters.find_by_type_value_req.Attribute_Value, attribute_value, attribute_value_len)) {
                    if((tuples_len + sizeof(*tuple)) > (att_mtu - 1)) {
                        break;
                    }
                    else {
                        tuple->Found_Attribute_Handle = Attribute_Handle;
                        if(att_db_attribute_group_end_get(&context->att_db_info, Attribute_Handle, &Group_End_Handle)) {
                            tuple->Group_End_Handle = Group_End_Handle;
                        }
                        else {
                            tuple->Group_End_Handle = Attribute_Handle;
                        }
                        tuples_len += sizeof(*tuple);
                        if((tuple->Group_End_Handle < received_pdu->parameters.find_by_type_value_req.Ending_Handle)
                            && (tuple->Group_End_Handle != 0xFFFF)) {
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
                        && (Attribute_Handle != 0xFFFF)) {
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
        att_pdu_send(bearer, send_pdu, send_pdu_len);
    }
    else {
        DBG_EPRINTF("Attribute_Opcode=0x%x is not implemented!!!\n", received_pdu->Attribute_Opcode);
    }
    fsm_state_change(&bearer->server_fsm, ATT_SERVER_STATE_IDLE);
}

static void att_server_fsm_other_handle(att_bearer_t *bearer, void *att_server_ind_param)
{
    DBG_EPRINTF("unknow state!!!\n");
}

static void att_gap_events_handle(gap_event_id_t event_id, void *event_param, void *original_param)
{
    att_context_t *context = original_param;

    if(event_id == GAP_EVT_PERIPHERAL_CONNECTED) {
        gap_evt_peripheral_connected_param_t *gap_event_param = event_param;
        if(context->gap_handle == gap_event_param->peripheral_handle) {
            context->att_bearer.bearer_type = ATT_BEARER_UNENHANCED;
            context->att_bearer.send_ready = true;
            context->att_bearer.notification_in_process = NULL;
            context->att_bearer.channel.Connection_Handle = gap_event_param->Connection_Handle;
            context->att_bearer.channel.Local_Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
            context->att_bearer.channel.Peer_Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
            context->att_bearer.channel.mode = L2CAP_MODE_BASIC_L2CAP;
            context->att_bearer.channel.MTU = ATT_MTU_DEFAULT;
            context->att_bearer.channel.MPS = ATT_MTU_DEFAULT;
            context->att_bearer.channel.sent_param = &context->att_bearer;
            context->att_bearer.channel.sent_cb = att_l2cap_sent_cb;
            context->att_bearer.channel.receive_data = context->att_bearer.receive_buffer;
            context->att_bearer.channel.received_param = &context->att_bearer;
            context->att_bearer.channel.received_cb = att_l2cap_received_cb;
            l2cap_channel_register(&context->att_bearer.channel);
            fsm_init(&context->att_bearer.server_fsm, att_server_fsm_table, sizeof(att_server_fsm_table)/sizeof(att_server_fsm_table[0]), ATT_SERVER_STATE_IDLE, (void *)att_server_fsm_other_handle, &context->att_bearer);
        }
    }
    else if(event_id == GAP_EVT_PERIPHERAL_DISCONNECTED) {
        gap_evt_peripheral_disconnected_param_t *gap_event_param = event_param;
        if(context->gap_handle == gap_event_param->peripheral_handle) {
            context->att_bearer.bearer_type = ATT_BEARER_NULL;
            l2cap_channel_unregister(&context->att_bearer.channel);
        }
    }
}

void att_alloc(uint8_t *att_context_handle, att_context_t *context)
{
    if(att_handle_alloc(context, att_context_handle)) {
        return;
    }
    DBG_EPRINTF("context=0x%x alloc failed!!!\n", context);
}

void att_init(uint8_t att_context_handle, uint8_t gap_handle, gap_role_type_t gap_role)
{
    att_context_t *context = NULL;

    context = att_context_get(att_context_handle);
    if(context) {
        context->gap_handle = gap_handle;
        context->gap_role = gap_role;
        context->gap_events_handler_node.handle = att_gap_events_handle;
        context->gap_events_handler_node.original_param = context;
        gap_events_handler_register(&context->gap_events_handler_node);
    }
    else {
        DBG_EPRINTF("att_context_handle=0x%x invalid!!!\r\n", att_context_handle);
    }
}

static att_bearer_t *att_can_send_bearer_get(att_context_t *context)
{
    uint8_t i = 0;
    att_bearer_t *bearer = NULL;

    // 先查看EATT bearer
    for(i = 0; i < EATT_BEARER_NUM; i++) {
        bearer = &context->eatt_bearers[i];
        if((bearer->bearer_type != ATT_BEARER_NULL) && bearer->send_ready && !bearer->notification_in_process) {
            return bearer;
        }
    }
    // 再看ATT bearer
    bearer = &context->att_bearer;
    if((bearer->bearer_type != ATT_BEARER_NULL) && bearer->send_ready && !bearer->notification_in_process) {
        return bearer;
    }
    else {
        // 若没有可用的bearer，则先挂到已创建的EATT bearer
        for(i = 0; i < EATT_BEARER_NUM; i++) {
            bearer = &context->eatt_bearers[i];
            if(bearer->bearer_type != ATT_BEARER_NULL) {
                return bearer;
            }
        }
        // 最后挂到ATT bearer
        bearer = &context->att_bearer;
        if(bearer->bearer_type != ATT_BEARER_NULL) {
            return bearer;
        }
    }
    DBG_EPRINTF("failed! context=0x%x\n", context);
    return NULL;
}

static void att_can_send_notification_cb(void *param)
{
    att_bearer_t *bearer = param;
    att_context_t *context = att_context_get_by_bearer(bearer);
    att_msg_node_t *msg = context->msg_in_process;
    att_pdu_t *send_pdu = (att_pdu_t *)bearer->send_buffer;
    uint16_t send_pdu_len = 0;
    uint16_t att_mtu = bearer->mtu ? bearer->mtu : ATT_MTU_DEFAULT;

    if(msg->id == ATT_MSG_SERVER_NOTIFICATION) {
        void *params[1] = {0};
        att_attribute_t *attribute = att_db_attribute_get(&context->att_db_info, msg->param.server_notification.Attribute_Handle);
        send_pdu->Attribute_Opcode = ATT_HANDLE_VALUE_NTF_OPCODE;
        send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
        send_pdu->parameters.handle_value_ntf.Attribute_Handle = msg->param.server_notification.Attribute_Handle;
        send_pdu_len += sizeof(send_pdu->parameters.handle_value_ntf.Attribute_Handle);
        if((att_mtu - 3) > attribute->value_len) {
            memcpy(send_pdu->parameters.handle_value_ntf.Attribute_Value, attribute->value, attribute->value_len);
            send_pdu_len += attribute->value_len;
        }
        else {
            memcpy(send_pdu->parameters.handle_value_ntf.Attribute_Value, attribute->value, att_mtu - 3);
            send_pdu_len += att_mtu - 3;
        }
        att_pdu_send(bearer, send_pdu, send_pdu_len);
        // ATT_MSG_SERVER_NOTIFICATION处理完成
        context->msg_result.server_notification.status = ATT_MSG_STATUS_SUCCEEDED;
        params[0] = context;
        port_async_call_func(att_msg_process_finished, 1, params);
    }
    else if(msg->id == ATT_MSG_SERVER_INDICATION) {
        att_attribute_t *attribute = att_db_attribute_get(&context->att_db_info, msg->param.server_indication.Attribute_Handle);
        send_pdu->Attribute_Opcode = ATT_HANDLE_VALUE_IND_OPCODE;
        send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
        send_pdu->parameters.handle_value_ind.Attribute_Handle = msg->param.server_indication.Attribute_Handle;
        send_pdu_len += sizeof(send_pdu->parameters.handle_value_ind.Attribute_Handle);
        if((att_mtu - 3) > attribute->value_len) {
            memcpy(send_pdu->parameters.handle_value_ind.Attribute_Value, attribute->value, attribute->value_len);
            send_pdu_len += attribute->value_len;
        }
        else {
            memcpy(send_pdu->parameters.handle_value_ind.Attribute_Value, attribute->value, att_mtu - 3);
            send_pdu_len += att_mtu - 3;
        }
        att_pdu_send(bearer, send_pdu, send_pdu_len);
    }
}

static void att_try_to_process_next_msg(att_context_t *context)
{
    att_msg_node_t *msg = NULL;
    att_bearer_t *bearer = NULL;

    if(!context->msg_in_process) {
        msg = (att_msg_node_t *)pop_node_form_head(&context->msg_list);
        if(msg) {
            context->msg_in_process = msg;
            if((msg->id == ATT_MSG_SERVER_NOTIFICATION) || (msg->id == ATT_MSG_SERVER_INDICATION)) {
                bearer = att_can_send_bearer_get(context);
                context->notification_node.cb = att_can_send_notification_cb;
                context->notification_node.param = bearer;
                att_can_send_notification_add(bearer, &context->notification_node);
            }
        }
    }
}

void att_msg_process_finished(void **params)
{
    att_context_t *context = params[0];

    context->msg_in_process->cb(context->msg_in_process->cb_param, &context->msg_result);
    context->msg_in_process = NULL;
    att_try_to_process_next_msg(context);
}

void att_msg_push(uint8_t att_context_handle, att_msg_node_t *msg)
{
    att_context_t *context = NULL;

    DBG_IPRINTF("att_msg_push id=0x%x\n", msg->id);
    context = att_context_get(att_context_handle);
    add_node_to_tail(&context->msg_list, (node_t *)msg);
    att_try_to_process_next_msg(context);
}
