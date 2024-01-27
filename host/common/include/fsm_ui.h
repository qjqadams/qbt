#ifndef __FSM_UI_H
#define __FSM_UI_H

#include "fsm_common.h"

void fsm_init(fsm_t *fsm, fsm_table_t *fsm_table, uint8_t table_size, uint8_t init_state, fsm_handle_t other_handle, void *context);
void fsm_indication(fsm_t *fsm, uint8_t indication, void *param);
void fsm_state_change(fsm_t *fsm, uint8_t state);

#endif  // __FSM_UI_H