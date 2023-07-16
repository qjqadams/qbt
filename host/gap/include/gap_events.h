#ifndef _GAP_EVENTS_H
#define _GAP_EVENTS_H

typedef enum gap_event_id_u {
    GAP_EVT_OPENED,
    GAP_EVT_MODES_CHANGED,
} gap_event_id_t;

// GAP_EVT_OPENED
// No parameter

// GAP_EVT_MODES_CHANGED
typedef struct gap_evt_modes_changed_param_s {
    uint8_t Advertising_Handle;
    uint32_t modes;
} gap_evt_modes_changed_param_t;

#endif  // _GAP_EVENTS_H