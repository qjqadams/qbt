#ifndef _GAP_COMMON_H
#define _GAP_COMMON_H

#include "gap_events.h"

typedef enum gap_role_e {
    GAP_BROADCASTER_ROLE,
    GAP_OBSERVER_ROLE,
    GAP_PERIPHERAL_ROLE,
    GAP_CENTRAL_ROLE,
} gap_role_t;

typedef void (*gap_events_handle_t)(uint16_t event_id, void *param);

typedef struct gap_handler_node_s {
    struct node_s *next;
    gap_events_handle_t handle;
} gap_events_handler_node_t;

#endif  // _GAP_COMMON_H