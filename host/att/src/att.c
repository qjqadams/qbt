#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "att_common.h"
#include "att_pdu.h"
#include "l2cap_ui.h"
#include "hci_ui.h"
#include "att_db_ui.h"
#include "fsm_ui.h"

#define MAX_NUM_ATT_BEARER  (4)
#define ATT_MTU_DEFAULT  (23)
#define ATT_CHANNEL_MTU  (128)
#define MIN_ATT_ATTRIBUTE_HANDLE  (0x0001)
#define MAX_ATT_ATTRIBUTE_HANDLE  (0xFFFF)

typedef enum att_bearer_type_e {
    ATT_BEARER_NULL,
    ATT_BEARER_ENHANCED,
    ATT_BEARER_UNENHANCED,
} att_bearer_type_t;

typedef enum att_server_state_e {
    ATT_SERVER_STATE_IDLE,
    ATT_SERVER_STATE_TRANSACTION_ONGOING,
} att_server_state_t;

typedef struct att_server_state_transaction_ongoing_context_s {
    att_pdu_t *receive_pdu;
    uint16_t receive_pdu_len;
} att_server_state_transaction_ongoing_context_t;

typedef union att_server_state_context_s {
    att_server_state_transaction_ongoing_context_t transaction_ongoing;
} att_server_state_context_t;

typedef enum att_server_ind_e {
    ATT_SERVER_IND_PDU_RECEIVED,
    ATT_SERVER_IND_L2CAP_CAN_SEND_NOW,
} att_server_indication_t;

typedef struct att_server_ind_pdu_received_s {
    att_pdu_t *att_pdu;
    uint16_t att_pdu_len;
} att_server_ind_pdu_received_t;

typedef struct att_server_request_received_indication_param_s {
    uint16_t pdu_len;
    att_pdu_t *att_pdu;
} att_server_request_received_indication_param_t;

typedef struct att_bearer_s {
    att_bearer_type_t bearer_type;
    uint16_t  Connection_Handle;
    uint16_t Channel_ID;
    fsm_t server_fsm;
    att_server_state_context_t state_context;
    l2cap_channel_node_t channel;
    uint8_t channel_receive_buffer[ATT_CHANNEL_MTU];
    uint8_t channel_send_buffer[ATT_CHANNEL_MTU];
    l2cap_can_send_notification_node_t l2cap_notification_node;
    uint16_t mtu;
    // server context
    att_pdu_t *received_pdu;
    uint16_t received_pdu_len;
    att_server_state_t server_state;
    att_server_indication_t server_indication;
    void *server_param;

    // client context
    bool client_transaction_ongoing;
    uint8_t opcode_client_sent;
} att_bearer_t;
att_bearer_t att_bearers[MAX_NUM_ATT_BEARER] = {0};

typedef struct att_context_s {
    l2cap_events_handler_node_t l2cap_events_handler_node;
    hci_events_handler_node_t hci_events_handler_node;
    node_t *events_handler_list;
    node_t *can_send_notification_list;
} att_context_t;
static att_context_t att_context = {0};

static void att_server_state_idle_ind_pdu_received(att_bearer_t *bearer, att_server_ind_pdu_received_t *att_server_ind_param);
static void att_server_state_transaction_ongoing_ind_l2cap_can_send_now(att_bearer_t *bearer, void *att_server_ind_param);

fsm_table_t att_server_fsm_table[] = {
    {ATT_SERVER_STATE_IDLE, ATT_SERVER_IND_PDU_RECEIVED, (void *)att_server_state_idle_ind_pdu_received},
    {ATT_SERVER_STATE_TRANSACTION_ONGOING, ATT_SERVER_IND_L2CAP_CAN_SEND_NOW, (void *)att_server_state_transaction_ongoing_ind_l2cap_can_send_now},
};

void att_server_fsm(att_bearer_t *bearer);

static att_bearer_t *att_free_bearer_get(void)
{
    uint8_t i = 0;

    for(;i < MAX_NUM_ATT_BEARER; i++) {
        if(att_bearers[i].bearer_type == ATT_BEARER_NULL) {
            return &att_bearers[i];
        }
    }
    return NULL;
}

static att_bearer_t *att_bearer_find(uint16_t Connection_Handle, uint16_t Channel_ID)
{
    uint8_t i = 0;

    for(;i < MAX_NUM_ATT_BEARER; i++) {
        if((att_bearers[i].bearer_type != ATT_BEARER_NULL)
            && (att_bearers[i].Connection_Handle == Connection_Handle)
            && (att_bearers[i].Channel_ID == Channel_ID)) {
            return &att_bearers[i];
        }
    }
    return NULL;
}

static void att_bearer_free(att_bearer_t *bearer)
{
    if(bearer) {
        bearer->bearer_type = ATT_BEARER_NULL;
    }
}

uint8_t att_events_handler_register(att_events_handler_node_t *node)
{
    if(!add_node_to_tail(&att_context.events_handler_list, (node_t *)node)) {
        return false;
    }
    return true;
}

static void att_call_events_handler(uint8_t event_id, void *param)
{
    node_t *node_tmp = att_context.events_handler_list;
    att_events_handler_node_t *handler_node = NULL;

    while(node_tmp) {
        handler_node = (att_events_handler_node_t *)node_tmp;
        DBG_IPRINTF("att_call_events_handler\n");
        handler_node->handle(event_id, param);
        node_tmp = node_tmp->next;
    }
}

#if 0
static uint8_t att_server_rsp_can_send_now(void *param)
{
    att_bearer_t *bearer = (att_bearer_t *)param;

    return bearer->server_state == ATT_SERVER_TRANSACTION_ONGOING;
}
#endif

static void att_server_l2cap_can_send_notification_cb(void *param)
{
    att_bearer_t *bearer = (att_bearer_t *)param;

    fsm_indication(&bearer->server_fsm, ATT_SERVER_IND_L2CAP_CAN_SEND_NOW, NULL);
}

static void att_server_state_idle_ind_pdu_received(att_bearer_t *bearer, att_server_ind_pdu_received_t *att_server_ind_param)
{
    switch (att_server_ind_param->att_pdu->Attribute_Opcode)
    {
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
    case ATT_READ_MULTIPLE_VARIABLE_REQ_OPCODE:{
        bearer->state_context.transaction_ongoing.receive_pdu = att_server_ind_param->att_pdu;
        bearer->state_context.transaction_ongoing.receive_pdu_len = att_server_ind_param->att_pdu_len;
        bearer->l2cap_notification_node.Connection_Handle = bearer->Connection_Handle;
        bearer->l2cap_notification_node.Local_Channel_ID = bearer->Channel_ID;
        bearer->l2cap_notification_node.cb = att_server_l2cap_can_send_notification_cb;
        bearer->l2cap_notification_node.cb_param = bearer;
        l2cap_can_send_notification_add(&bearer->l2cap_notification_node);
        fsm_state_change(&bearer->server_fsm, ATT_SERVER_STATE_TRANSACTION_ONGOING);
        break;
    }
    case ATT_WRITE_CMD_OPCODE:
        break;

    case ATT_SIGNED_WRITE_CMD_OPCODE:
        break;

    default:
        break;
    }
}

static void att_server_state_transaction_ongoing_ind_l2cap_can_send_now(att_bearer_t *bearer, void *att_server_ind_param)
{
    att_pdu_t *received_pdu = bearer->state_context.transaction_ongoing.receive_pdu;
    uint16_t received_pdu_len = bearer->state_context.transaction_ongoing.receive_pdu_len;
    att_pdu_t *send_pdu = (att_pdu_t *)l2cap_send_buffer_get(bearer->Connection_Handle, bearer->Channel_ID);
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
            uint16_t attribute_value_len = 0;

            for(;;) {
                if(att_db_attribute_find_by_group_type(Starting_Handle
                    , received_pdu->parameters.read_by_group_type_req.Ending_Handle
                    , *(uuid16_t *)received_pdu->parameters.read_by_group_type_req.Attribute_Group_Type
                    , &group_start, &group_end)) {

                    // If the attribute value is longer than (ATT_MTU - 6) or 251 octets, whichever is smaller, then
                    // the first (ATT_MTU - 6) or 251 octets shall be included in this response.
                    att_db_attribute_value_info_read(group_start, &attribute_value_len, NULL);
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
                        att_db_attribute_value_read(tuple->Attribute_Handle, 0, attribute_value_len, tuple->Attribute_Value);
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
                send_pdu->parameters.error_rsp.Attribut_Handle_In_Error = Starting_Handle;
                send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND;
                send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
            }
            l2cap_packet_send(bearer->Connection_Handle, bearer->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
        }
        else {
            // TODO: send error
            DBG_EPRINTF("att_server_fsm: sizeof(Attribute_Group_Typed) != 2 is not supported!!!\n");
        }
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_BY_TYPE_REQ_OPCODE) {
        if((received_pdu_len - sizeof(received_pdu->Attribute_Opcode)
            - sizeof(received_pdu->parameters.read_by_type_req.Starting_Handle)
            - sizeof(received_pdu->parameters.read_by_type_req.Ending_Handle)) == 2) {
            att_read_by_type_rsp_parameter_tuple_t *tuple = send_pdu->parameters.read_by_type_rsp.tuple;
            uint16_t Starting_Handle = received_pdu->parameters.read_by_type_req.Starting_Handle;
            uint8_t tuples_len = 0;
            uint16_t Attribute_Handle = 0;
            uint16_t attribute_value_len = 0;

            for(;;) {
                if(att_db_attribute_find_by_type(Starting_Handle
                    , received_pdu->parameters.read_by_type_req.Ending_Handle
                    , *(uuid16_t *)received_pdu->parameters.read_by_type_req.Attribute_Type
                    , &Attribute_Handle)) {
                    
                    // If the attribute value is longer than (ATT_MTU - 4) or 253 octets, whichever is
                    // smaller, then the first (ATT_MTU - 4) or 253 octets shall be included in this response.
                    att_db_attribute_value_info_read(Attribute_Handle, &attribute_value_len, NULL);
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
                        att_db_attribute_value_read(tuple->Attribute_Handle, 0, attribute_value_len, tuple->Attribute_Value);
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
                send_pdu->parameters.error_rsp.Attribut_Handle_In_Error = Starting_Handle;
                send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND;
                send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
            }
            l2cap_packet_send(bearer->Connection_Handle, bearer->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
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
            if(att_db_attribute_find(Starting_Handle
                , received_pdu->parameters.find_information_req.Ending_Handle
                , &Attribute_Handle)) {
                
                if((tuples_len + sizeof(tuple->Format1)) > (att_mtu - 2)) {
                    break;
                }
                else {
                    tuple->Format1.Handle = Attribute_Handle;
                    tuple->Format1.uuid16 = att_db_attribute_type_get(tuple->Format1.Handle);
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
            send_pdu->parameters.error_rsp.Attribut_Handle_In_Error = Starting_Handle;
            send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        l2cap_packet_send(bearer->Connection_Handle, bearer->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_REQ_OPCODE) {
        att_read_rsp_parameter_t *att_read_rsp = &send_pdu->parameters.att_read_rsp;
        uint16_t Attribute_Handle = received_pdu->parameters.att_read_req.Attribute_Handle;
        uint16_t attribute_value_len = 0;

        // TODO: permissions checkout
        att_db_attribute_value_info_read(Attribute_Handle, &attribute_value_len, NULL);
        DBG_IPRINTF("Attribute_Handle=0x%x attribute_value_len=0x%x\n", Attribute_Handle, attribute_value_len);
        if(attribute_value_len > (att_mtu - 1)) {
            attribute_value_len = att_mtu - 1;
        }
        if(attribute_value_len) {
            send_pdu->Attribute_Opcode = ATT_READ_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            att_db_attribute_value_read(Attribute_Handle, 0, attribute_value_len, att_read_rsp->Attribute_Value);
            send_pdu_len += attribute_value_len;
        }
        else {
            send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_READ_REQ_OPCODE;
            send_pdu->parameters.error_rsp.Attribut_Handle_In_Error = Attribute_Handle;
            send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_INVALID_HANDLE;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        l2cap_packet_send(bearer->Connection_Handle, bearer->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
    }
    else if(received_pdu->Attribute_Opcode == ATT_READ_BLOB_REQ_OPCODE) {
        att_read_blob_rsp_parameter_t *att_read_blob_rsp = &send_pdu->parameters.att_read_blob_rsp;
        att_read_blob_req_parameter_t *att_read_blob_req = &received_pdu->parameters.att_read_blob_req;
        uint16_t attribute_value_len = 0;

        // TODO: permissions checkout
        att_db_attribute_value_info_read(att_read_blob_req->Attribute_Handle, &attribute_value_len, NULL);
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
            att_db_attribute_value_read(att_read_blob_req->Attribute_Handle, att_read_blob_req->Value_Offset, attribute_value_len, att_read_blob_rsp->Part_Attribute_Value);
            send_pdu_len += attribute_value_len;
        }
        else {
            send_pdu->Attribute_Opcode = ATT_ERROR_RSP_OPCODE;
            send_pdu_len += sizeof(send_pdu->Attribute_Opcode);
            send_pdu->parameters.error_rsp.Request_Opcode_In_Error = ATT_READ_BLOB_REQ_OPCODE;
            send_pdu->parameters.error_rsp.Attribut_Handle_In_Error = att_read_blob_req->Attribute_Handle;
            send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_INVALID_HANDLE;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        l2cap_packet_send(bearer->Connection_Handle, bearer->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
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
        uint8_t *attribute_value = NULL;
        uint16_t Group_End_Handle = 0;

        for(;;) {
            if(att_db_attribute_find_by_type(Starting_Handle
                , received_pdu->parameters.find_by_type_value_req.Ending_Handle
                , received_pdu->parameters.find_by_type_value_req.Attribute_Type
                , &Attribute_Handle)) {
                att_db_attribute_value_info_read(Attribute_Handle, &attribute_value_len, &attribute_value);
                if((attribute_value_len == src_attribute_value_len) 
                    && !memcmp(received_pdu->parameters.find_by_type_value_req.Attribute_Value, attribute_value, attribute_value_len)) {
                    if((tuples_len + sizeof(*tuple)) > (att_mtu - 1)) {
                        break;
                    }
                    else {
                        tuple->Found_Attribute_Handle = Attribute_Handle;
                        if(att_db_attribute_group_end_get(Attribute_Handle, &Group_End_Handle)) {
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
            send_pdu->parameters.error_rsp.Attribut_Handle_In_Error = Starting_Handle;
            send_pdu->parameters.error_rsp.Error_Code = ATT_ERR_CODE_ATTRIBUTE_NOT_FOUND;
            send_pdu_len += sizeof(send_pdu->parameters.error_rsp);
        }
        l2cap_packet_send(bearer->Connection_Handle, bearer->Channel_ID, (uint8_t *)send_pdu, send_pdu_len);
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

static void att_channel_handle(uint16_t Connection_Handle, uint16_t Channel_ID, uint8_t *channel_data, uint16_t data_len)
{
    att_bearer_t *bearer = NULL;

    bearer = att_bearer_find(Connection_Handle, Channel_ID);
    if(bearer) {
        // TODO: Determine whether the data is valid
        att_server_ind_pdu_received_t att_server_ind_param = {0};

        att_server_ind_param.att_pdu = (att_pdu_t *)channel_data;
        att_server_ind_param.att_pdu_len = data_len;
        fsm_indication(&bearer->server_fsm, ATT_SERVER_IND_PDU_RECEIVED, &att_server_ind_param);
    }
    else {
        DBG_EPRINTF("att_channel_handle: att_bearer_find(0x%x, 0x%x)\n", Connection_Handle, Channel_ID);
    }
}

static void att_hci_events_handler(uint16_t event_id, void *param, void *original_param)
{
    if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        hci_event_packet_t *event_packet = param;
        att_bearer_t *bearer = NULL;

        if(event_packet->header.Event_Code == HCI_DISCONNECTION_COMPLETE_EVENT_CODE) {
            bearer = att_bearer_find(event_packet->Event_Parameter.HCI_Disconnection_Complete.Connection_Handle, L2CAP_CID_LE_ATTRIBUTE_PROTOCOL);
            if(bearer) {
                l2cap_channel_unregister(&bearer->channel);
                att_bearer_free(bearer);
                DBG_IPRINTF("att_bearer_free: Connection_Handle=0x%x CID=0x%x\n"
                    , event_packet->Event_Parameter.HCI_Disconnection_Complete.Connection_Handle, L2CAP_CID_LE_ATTRIBUTE_PROTOCOL);
            }
        }
        else if((event_packet->header.Event_Code == HCI_META_EVENT_CODE) 
            && (event_packet->Event_Parameter.HCI_LE_Meta_event.Subevent_Code == HCI_LE_ENHANCED_CONNECTION_COMPLETE_V1_SUBEVENT_CODE)) {
            bearer = att_free_bearer_get();
            if(!bearer) {
                // TODO: disconnect
                DBG_EPRINTF("att_hci_events_handler: att_free_bearer_get fialed!!!\n");
            }
            else {
                att_bearer_connected_param_t param = {0};

                bearer->bearer_type = ATT_BEARER_UNENHANCED;
                bearer->Connection_Handle = event_packet->Event_Parameter.HCI_LE_Enhanced_Connection_Complete_v1.Connection_Handle;
                bearer->Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
                fsm_init(&bearer->server_fsm, att_server_fsm_table, sizeof(att_server_fsm_table)/sizeof(att_server_fsm_table[0]), ATT_SERVER_STATE_IDLE, (void *)att_server_fsm_other_handle, bearer);
                bearer->channel.Connection_Handle = bearer->Connection_Handle;
                bearer->channel.Local_Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
                bearer->channel.Peer_Channel_ID = L2CAP_CID_LE_ATTRIBUTE_PROTOCOL;
                bearer->channel.mode = L2CAP_MODE_BASIC_L2CAP;
                bearer->channel.MTU = ATT_MTU_DEFAULT;
                bearer->channel.MPS = bearer->channel.MTU;
                bearer->channel.receive_data = bearer->channel_receive_buffer;
                bearer->channel.send_data = bearer->channel_send_buffer;
                bearer->channel.handle = att_channel_handle;
                l2cap_channel_register(&bearer->channel);
                param.Connection_Handle = bearer->Connection_Handle;
                param.Channel_ID = bearer->Channel_ID;
                att_call_events_handler(ATT_EVT_BEARER_CONNECTED, &param);
            }
        }
    }
}

void att_init(void)
{
    DBG_IPRINTF("att_init start\r\n");
    att_context.hci_events_handler_node.handle = att_hci_events_handler;
    hci_events_handler_register(&att_context.hci_events_handler_node);
}
