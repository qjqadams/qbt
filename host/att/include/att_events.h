#ifndef _ATT_EVENTS_H
#define _ATT_EVENTS_H

#include "att_pdu.h"

typedef enum att_evt_id_u {
    ATT_EVT_OPENED,
} att_evt_id_t;

typedef union att_evt_param_u att_evt_param_t;

typedef void (*att_evt_handle_t)(att_evt_id_t evt_id, att_evt_param_t *evt_param, void *original_param);

typedef struct att_evt_handler_node_s {
    struct node_s *next;
    void *original_param;
    att_evt_handle_t handle;
} att_evt_handler_node_t;

// ATT_EVT_OPENED
typedef struct att_evt_opened_param_s {
    gap_handle_t gap_handle;
} att_evt_opened_param_t;

typedef union att_evt_param_u {
    att_evt_opened_param_t opened;
} att_evt_param_t;


#endif  // _ATT_EVENTS_H