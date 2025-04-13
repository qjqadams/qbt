#ifndef _ATT_REQ_H
#define _ATT_REQ_H

#include <stdlib.h>
#include "list_ui.h"
#include "att_pdu.h"

typedef void *gap_handle_t;

typedef enum att_req_id_u {
    ATT_REQ_HANDLE_VALUE_IND,
    ATT_REQ_HANDLE_VALUE_NTF,
    ATT_REQ_READ_BY_GROUP_TYPE_REQ,
    ATT_REQ_READ_BY_TYPE_REQ,
    ATT_REQ_READ_REQ,
    ATT_REQ_FIND_INFORMATION_REQ,
} att_req_id_t;

typedef enum att_req_status_u {
    ATT_REQ_STATUS_SUCCEEDED,
} att_req_status_t;

// ATT_REQ_HANDLE_VALUE_IND
typedef struct att_req_handle_value_ntf_param_s {
    gap_handle_t gap_handle;
    uint16_t Attribute_Handle;
} att_req_handle_value_ntf_param_t;

typedef struct att_req_handle_value_ntf_result_param_u {
    gap_handle_t gap_handle;
} att_req_handle_value_ntf_result_param_t;

// ATT_REQ_HANDLE_VALUE_IND
typedef struct att_req_handle_value_ind_param_s {
    gap_handle_t gap_handle;
    uint16_t Attribute_Handle;
} att_req_handle_value_ind_param_t;

typedef struct att_req_handle_value_ind_result_param_u {
    gap_handle_t gap_handle;
    att_pdu_t *att_pdu;
    uint16_t pdu_len;
} att_req_handle_value_ind_result_param_t;

// ATT_REQ_READ_BY_GROUP_TYPE_REQ
typedef struct att_req_read_by_group_type_req_param_s {
    gap_handle_t gap_handle;
    uint16_t Starting_Handle;
    uint16_t Ending_Handle;
    uuid16_t Attribute_Group_Type;
} att_req_read_by_group_type_req_param_t;

typedef struct att_req_read_by_group_type_req_result_param_u {
    gap_handle_t gap_handle;
    att_pdu_t *att_pdu;
    uint16_t pdu_len;
} att_req_read_by_group_type_req_result_param_t;

// ATT_REQ_READ_BY_TYPE_REQ
typedef struct att_req_read_by_type_req_param_s {
    gap_handle_t gap_handle;
    uint16_t Starting_Handle;
    uint16_t Ending_Handle;
    uuid16_t Attribute_Type;
} att_req_read_by_type_req_param_t;

typedef struct att_req_read_by_type_req_result_param_u {
    gap_handle_t gap_handle;
    att_pdu_t *att_pdu;
    uint16_t pdu_len;
} att_req_read_by_type_req_result_param_t;

// ATT_REQ_READ_REQ
typedef struct att_req_read_req_param_s {
    gap_handle_t gap_handle;
    uint16_t Attribute_Handle;
} att_req_read_req_param_t;

typedef struct att_req_read_req_result_param_u {
    gap_handle_t gap_handle;
    att_pdu_t *att_pdu;
    uint16_t pdu_len;
} att_req_read_req_result_param_t;

// ATT_REQ_FIND_INFORMATION_REQ
typedef struct att_req_find_information_req_param_s {
    gap_handle_t gap_handle;
    uint16_t Starting_Handle;
    uint16_t Ending_Handle;
} att_req_find_information_req_param_t;

typedef struct att_req_find_information_req_result_param_u {
    gap_handle_t gap_handle;
    att_pdu_t *att_pdu;
    uint16_t pdu_len;
} att_req_find_information_req_result_param_t;

typedef union att_req_param_u {
    gap_handle_t gap_handle;
    att_req_handle_value_ind_param_t handle_value_ind;
    att_req_handle_value_ntf_param_t handle_value_ntf;
    att_req_read_by_group_type_req_param_t read_by_group_type_req;
    att_req_read_by_type_req_param_t read_by_type_req;
    att_req_read_req_param_t read_req;
    att_req_find_information_req_param_t find_information_req;
} att_req_param_t;

typedef union att_req_result_param_u {
    gap_handle_t gap_handle;
    att_req_handle_value_ntf_result_param_t handle_value_ntf;
    att_req_handle_value_ind_result_param_t handle_value_ind;
    att_req_read_by_group_type_req_result_param_t read_by_group_type_req;
    att_req_read_by_type_req_result_param_t read_by_type_req;
    att_req_read_req_result_param_t read_req;
    att_req_find_information_req_result_param_t find_information_req;
} att_req_result_param_t;

typedef struct att_req_result_s {
    att_req_id_t id;
    att_req_status_t status;
    att_req_result_param_t param;
} att_req_result_t;

typedef void (*att_req_cb_t)(void *original_param, att_req_result_t *result);

typedef struct att_req_s {
    struct node_s *next;
    att_req_id_t id;
    att_req_param_t param;
    att_req_cb_t cb;
    void *original_param;
} att_req_t;

#endif  // _ATT_REQ_H