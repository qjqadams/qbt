#ifndef _SM_REQ_H
#define _SM_REQ_H

#include <stdlib.h>
#include "list_ui.h"
#include "sm_cmd.h"

typedef enum sm_req_id_u {
    SM_REQ_START_SECURITY,
} sm_req_id_t;

typedef enum sm_req_status_u {
    SM_REQ_STATUS_SUCCEEDED,
} sm_req_status_t;

// SM_REQ_START_SECURITY
typedef struct sm_req_start_security_param_s {
    gap_handle_t gap_handle;
    uint8_t IO_Capability;
    uint8_t AuthReq;
    uint8_t Maximum_Encryption_Key_Size;
    uint8_t Initiator_Key_Distribution;
    uint8_t Responder_Key_Distribution;
} sm_req_start_security_param_t;

typedef struct sm_req_start_security_result_param_u {
    gap_handle_t gap_handle;
} sm_req_start_security_result_param_t;

typedef union sm_req_param_u {
    gap_handle_t gap_handle;
    sm_req_start_security_param_t start_security;
} sm_req_param_t;

typedef union sm_req_result_param_u {
    gap_handle_t gap_handle;
    sm_req_start_security_result_param_t start_security;
} sm_req_result_param_t;

typedef struct sm_req_result_s {
    sm_req_id_t id;
    sm_req_status_t status;
    sm_req_result_param_t param;
} sm_req_result_t;

typedef void (*sm_req_cb_t)(void *original_param, sm_req_result_t *result);

typedef struct sm_req_s {
    struct node_s *next;
    sm_req_id_t id;
    sm_req_param_t param;
    sm_req_cb_t cb;
    void *original_param;
} sm_req_t;

#endif  // _SM_REQ_H