#ifndef _ATT_BEARER_REQ_H
#define _ATT_BEARER_REQ_H

#include <stdlib.h>
#include "list_ui.h"
#include "att_pdu.h"

typedef void *att_bearer_handle_t;

typedef enum att_bearer_req_id_u {
    ATT_BEARER_REQ_HANDLE_VALUE_NTF,
    ATT_BEARER_REQ_HANDLE_VALUE_IND,
} att_bearer_req_id_t;

typedef enum att_bearer_req_status_u {
    ATT_BEARER_REQ_STATUS_SUCCEEDED,
} att_bearer_req_status_t;

// ATT_BEARER_REQ_HANDLE_VALUE_IND
typedef struct att_bearer_req_handle_value_ntf_param_s {
    att_bearer_handle_t bearer_handle;
    uint16_t Attribute_Handle;
} att_bearer_req_handle_value_ntf_param_t;

// ATT_BEARER_REQ_HANDLE_VALUE_IND
typedef struct att_bearer_req_handle_value_ind_param_s {
    att_bearer_handle_t bearer_handle;
    uint16_t Attribute_Handle;
} att_bearer_req_handle_value_ind_param_t;

typedef union att_bearer_req_param_u {
    att_bearer_handle_t bearer_handle;
    att_bearer_req_handle_value_ntf_param_t handle_value_ntf;
    att_bearer_req_handle_value_ind_param_t handle_value_ind;
} att_bearer_req_param_t;

typedef void (*att_bearer_req_cb_t)(void *cb_param, att_pdu_t *pdu);

typedef struct att_bearer_req_node_s {
    struct node_s *next;
    att_bearer_req_id_t id;
    att_bearer_req_param_t param;
    att_bearer_req_cb_t cb;
    void *cb_param;
} att_bearer_req_node_t;

#endif  // _ATT_BEARER_REQ_H