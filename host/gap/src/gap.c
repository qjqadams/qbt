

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


static gap_role_info_t *gap_role_info_get_by_handle(uint8_t role_handle)
{
    if(role_handle < MAX_NUM_GAP_ROLE && gap_context.gap_role_info[role_handle].info) {
        return &gap_peripheral_role_info[role_handle];
    }
    return NULL;
}

static void gap_peripheral_role_info_remove_by_handle(uint8_t role_handle)
{
    if(role_handle < MAX_NUM_PERIPHERAL_ROLE && gap_peripheral_role_info[role_handle].is_valid) {
        gap_peripheral_role_info[role_handle].is_valid = false;
    }
}

static hci_data_flow_info_t *hci_empty_data_flow_info_get(void)
{
    uint8_t i = 0;

    for(; i < MAX_NUM_CONNECTION; i++) {
        if(!hci_context.data_flow_info[i].is_valid) {
            hci_context.data_flow_info[i].is_valid = true;
            return &hci_context.data_flow_info[i];
        }
    }
    return NULL;
}

uint8_t gap_role_create(gap_role_t role, uint8_t *role_handle)
{
    switch() {
    case GAP_PERIPHERAL_ROLE:
    default:
        break;
    }
}



