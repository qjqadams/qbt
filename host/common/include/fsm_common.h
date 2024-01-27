#ifndef __FSM_COMMON_H
#define __FSM_COMMON_H

#include "stdint.h"

typedef void (*fsm_handle_t)(void *data, void *param);

typedef struct fsm_table_s {
    uint8_t state;
    uint8_t indication;
    fsm_handle_t handle;
} fsm_table_t;

typedef struct fsm_s {
    fsm_table_t *fsm_table;
    uint8_t table_size;
    uint8_t cur_state;
    fsm_handle_t other_handle;
    void *context;
} fsm_t;

#endif  // __FSM_COMMON_H
