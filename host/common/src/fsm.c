#define DBG_LEVEL  (DBG_LEVEL_WARNING)
#include "debug_log.h"
#include "fsm_common.h"

void fsm_init(fsm_t *fsm, fsm_table_t *fsm_table, uint8_t table_size, uint8_t init_state, fsm_handle_t other_handle, void *context)
{
    fsm->fsm_table = fsm_table;
    fsm->table_size = table_size;
    fsm->cur_state = init_state;
    fsm->other_handle = other_handle;
    fsm->context = context;
}

void fsm_indication(fsm_t *fsm, uint8_t indication, void *param)
{
    uint8_t i = 0;

    DBG_IPRINTF("fsm = 0x%x  cur_state = 0x%x  indication = 0x%x\n", fsm, fsm->cur_state, indication);
    for(i = 0; i < fsm->table_size; i++) {
        if((fsm->fsm_table[i].state == fsm->cur_state) && (fsm->fsm_table[i].indication == indication)) {
            fsm->fsm_table[i].handle(fsm->context, param);
            return;
        }
    }
    if(fsm->other_handle) {
        fsm->other_handle(fsm->context, param);
    }
}

void fsm_state_change(fsm_t *fsm, uint8_t state)
{
    fsm->cur_state = state;
}

uint8_t fsm_state_get(fsm_t *fsm)
{
    return fsm->cur_state;
}