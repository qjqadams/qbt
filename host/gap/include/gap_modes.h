#ifndef _GAP_MODES_H
#define _GAP_MODES_H

typedef gap_mode_type_s {
    GAP_NON_CONNECTABLE_MODE,
    GAP_UNDIRECTED_CONNECTABLE_MODE,
} gap_mode_type_t;

typedef gap_state_entering_mode_s {
    GAP_STATE_IDLE,
    GAP_WAITING_TO_SET_ADV_PARAM,
    GAP_WAITING_TO_SET_ADV_DATA,
    GAP_WAITING_TO_ENABLE_ADV,
    GAP_UNDIRECTED_CONNECTABLE_MODE,
} gap_state_entering_mode_t;

#endif  // _GAP_MODES_H