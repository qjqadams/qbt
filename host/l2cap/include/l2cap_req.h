#ifndef _L2AP_REQ_H_
#define _L2AP_REQ_H_

#include <stdlib.h>

typedef void *l2cap_channel_handle_t;

typedef enum l2cap_req_id_u {
    L2CAP_REQ_SEND,
} l2cap_req_id_t;

typedef enum l2cap_req_status_u {
    L2CAP_REQ_STATUS_SUCCEEDED,
    L2CAP_REQ_STATUS_REQ_INVALID,
} l2cap_req_status_t;

// L2CAP_SEND
typedef struct l2cap_req_send_param_s {
    l2cap_channel_handle_t channel_handle;
    uint8_t *data;
    uint16_t len;
} l2cap_req_send_param_t;

typedef struct l2cap_req_send_result_param_s {
    l2cap_channel_handle_t channel_handle;
} l2cap_req_send_result_param_t;

typedef union l2cap_req_param_u {
    l2cap_req_send_param_t send;
} l2cap_req_param_t;

typedef struct l2cap_req_result_param_u {
    l2cap_req_send_result_param_t send;
} l2cap_req_result_param_t;

typedef struct l2cap_req_result_s {
    l2cap_req_id_t id;
    l2cap_req_status_t status;
    l2cap_req_result_param_t param;
} l2cap_req_result_t;

typedef void (*l2cap_req_cb_t)(void *original_param, l2cap_req_result_t *result);

typedef struct l2cap_req_node_s {
    struct node_s *next;
    l2cap_req_id_t id;
    l2cap_req_param_t param;
    l2cap_req_cb_t cb;
    void *original_param;
} l2cap_req_node_t;

typedef union l2cap_req_context_u {
    l2cap_b_frame_header_t b_frame_header;
} l2cap_req_context_t;

#endif  // _L2AP_REQ_H_