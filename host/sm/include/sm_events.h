#ifndef _SM_EVENTS_H
#define _SM_EVENTS_H

typedef enum sm_evt_id_u {
    SM_EVT_SECURITY_ESTABLISHED,
} sm_evt_id_t;

typedef union sm_evt_param_u sm_evt_param_t;

typedef void (*sm_evt_handle_t)(sm_evt_id_t evt_id, sm_evt_param_t *evt_param, void *original_param);

typedef struct sm_evt_handler_node_s {
    struct node_s *next;
    void *original_param;
    sm_evt_handle_t handle;
} sm_evt_handler_node_t;

// SM_EVT_SECURITY_ESTABLISHED
typedef struct sm_evt_security_established_param_s {
    gap_handle_t gap_handle;
} sm_evt_security_established_param_t;

typedef union sm_evt_param_u {
    sm_evt_security_established_param_t security_established;
} sm_evt_param_t;

#endif  // _SM_EVENTS_H