

#define MAX_NUM_GAP_ROLE  (2)

typedef struct gap_role_s {
    GAP_BROADCASTER_ROLE,
    GAP_OBSERVER_ROLE,
    GAP_PERIPHERAL_ROLE,
    GAP_CENTRAL_ROLE,
} gap_role_t;

typedef struct gap_broadcaster_role_info_s {
    uint8_t is_valid;
    uint8_t Advertising_Handle;
} gap_broadcaster_role_info_t;

typedef struct gap_observer_role_info_s {
} gap_observer_role_info_t;

typedef struct gap_peripheral_role_info_s {
    uint8_t is_valid;
    uint8_t Advertising_Handle;

} gap_peripheral_role_info_t;

typedef struct gap_central_role_info_s {
} gap_central_role_info_t;

typedef struct gap_role_info_s {
	uint8_t is_valid;
    gap_role_t role;
    union {
        gap_broadcaster_role_info_t broadcaster;
        gap_observer_role_info_t observer;
        gap_peripheral_role_info_t peripheral;
        gap_central_role_info_t central;
    } info;
} gap_role_info_t;

typedef struct gap_context_s {
    gap_role_info_t gap_role_info[MAX_NUM_GAP_ROLE];
} gap_context_t;
static gap_context_t gap_context = {0};


static gap_role_info_t *gap_role_info_get_by_handle(uint8_t gap_role_handle)
{
    if(gap_role_handle < MAX_NUM_GAP_ROLE && gap_context.gap_role_info[gap_role_handle].info) {
        return &gap_peripheral_role_info[gap_role_handle];
    }
    return NULL;
}

static void gap_role_info_remove_by_handle(uint8_t gap_role_handle)
{
    if(gap_role_handle < MAX_NUM_GAP_ROLE && gap_role_info[gap_role_handle].is_valid) {
        gap_role_info[gap_role_handle].is_valid = false;
    }
}

static gap_role_info_t *gap_empty_role_info_get(uint8_t *role_index)
{
    uint8_t i = 0;

	for(; i < MAX_NUM_GAP_ROLE; i++) {
		if(!gap_role_info[i].is_valid) {
			gap_role_info[i].is_valid = true;
			*role_index = i;
			return &gap_role_info[i];
		} 
	}
	return NULL;
}

uint8_t gap_role_create(gap_role_t role, uint8_t *gap_role_handle)
{
	gap_role_info_t *role_info = NULL;
	uint8_t role_index = 0;

	role_info = gap_empty_role_info_get(&role_index);
	if(!role_info) {
		return false;
	}
	gap_role_handle = role_index;
    switch(role) {
    case GAP_PERIPHERAL_ROLE:
		role_info->role = role;
        role_info->info.peripheral.Advertising_Handle = role_index;
		break;
    default:
        break;
    }
    return true;
}

uint8_t gap_role_delete(uint8_t gap_role_handle)
{

}

uint8_t gap_undirected_connectable_mode_enter(uint8_t gap_role_handle)
{
	gap_role_info_t *role_info = NULL;

    role_info = gap_role_info_get_by_handle(gap_role_handle);
    if() {
        
    }
    if(role_info) {


    }
}



