#ifndef _ATT_REQ_H
#define _ATT_REQ_H

#include <stdlib.h>
#include "list_ui.h"
#include "att_pdu.h"

typedef void *gap_handle_t;

typedef enum att_req_id_u {
    ATT_REQ_HANDLE_VALUE_NTF,
    ATT_REQ_HANDLE_VALUE_IND,
} att_req_id_t;

typedef enum att_req_status_u {
    ATT_REQ_STATUS_SUCCEEDED,
} att_req_status_t;

// ATT_REQ_HANDLE_VALUE_IND
typedef struct att_req_handle_value_ntf_param_s {
    gap_handle_t gap_handle;
    uint16_t Attribute_Handle;
} att_req_handle_value_ntf_param_t;

// ATT_REQ_HANDLE_VALUE_IND
typedef struct att_req_handle_value_ind_param_s {
    gap_handle_t gap_handle;
    uint16_t Attribute_Handle;
} att_req_handle_value_ind_param_t;

typedef union att_req_param_u {
    gap_handle_t gap_handle;
    att_req_handle_value_ntf_param_t handle_value_ntf;
    att_req_handle_value_ind_param_t handle_value_ind;
} att_req_param_t;

typedef void (*att_req_cb_t)(void *cb_param, att_pdu_t *pdu);

typedef struct att_req_node_s {
    struct node_s *next;
    att_req_id_t id;
    att_req_param_t param;
    att_req_cb_t cb;
    void *cb_param;
} att_req_t;

#endif  // _ATT_REQ_H