#ifndef _GATT_REQ_H_
#define _GATT_REQ_H_

#include <stdlib.h>

typedef enum gatt_req_id_e {
    GATT_REQ_LOCAL_ATTRIBUTE_UPDATE,
    GATT_REQ_REMOTE_ATTRIBUTE_READ,
    GATT_REQ_REMOTE_ATTRIBUTE_WRITE,
} gatt_req_id_t;

typedef enum gatt_req_status_e {
    GATT_REQ_STATUS_SUCCEEDED,
    GATT_REQ_STATUS_ATTRIBUTE_READ_CONTINUE,
} gatt_req_status_t;

// GATT_REQ_REMOTE_ATTRIBUTE_READ
typedef struct gatt_req_remote_attribute_read_param_s {
    gap_handle_t gap_handle;
    uint16_t attribute_handle;
} gatt_req_remote_attribute_read_param_t;

typedef struct gatt_req_remote_attribute_read_result_param_s {
    gap_handle_t gap_handle;
    uint8_t value;
    uint8_t value_len;
} gatt_req_remote_attribute_read_result_param_t;

typedef struct gatt_req_result_param_s {
    gap_handle_t gap_handle;
    gatt_req_remote_attribute_read_result_param_t attribute_read;
} gatt_req_result_param_t;

typedef union gatt_req_param_u {
    gap_handle_t gap_handle;
    gatt_req_remote_attribute_read_param_t attribute_read;
} gatt_req_param_t;

typedef struct gatt_req_result_s {
    gatt_req_id_t id;
    gatt_req_status_t status;
    gatt_req_result_param_t param;
} gatt_req_result_t;

typedef void (*gatt_req_cb_t)(void *original_param, gatt_req_result_t *result);

typedef struct gatt_req_s {
    struct node_s *next;
    gatt_req_id_t id;
    gatt_req_param_t param;
    gatt_req_cb_t cb;
    void *original_param;
} gatt_req_t;

#endif  // _GATT_REQ_H_