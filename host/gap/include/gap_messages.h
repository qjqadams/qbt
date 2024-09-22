#ifndef _GAP_MESSAGES_H
#define _GAP_MESSAGES_H

#include <stdlib.h>
#include "list_ui.h"
#include "gap_modes.h"

typedef enum gap_msg_id_u {
    GAP_MSG_PERIPHERAL_MODES_ENTER,
    GAP_MSG_PERIPHERAL_MODES_EXIT,
} gap_msg_id_t;

typedef enum gap_msg_status_u {
    GAP_MSG_STATUS_SUCCEEDED,
} gap_msg_status_t;

typedef enum gap_address_generation_mode_e {
    GAP_ADDRESS_GENERATION_MODE_PUBLIC,
    GAP_ADDRESS_GENERATION_MODE_RANDOM,
    GAP_ADDRESS_GENERATION_MODE_RESOLVABLE_PRIVATE,
} gap_address_generation_mode_t;

// GAP_MSG_PERIPHERAL_MODES_ENTER
typedef struct gap_msg_peripheral_modes_enter_param_s {
    uint8_t peripheral_handle;
    gap_peripheral_modes_t peripheral_modes;
    gap_address_generation_mode_t generation_mode;
    uint8_t random_address_to_use[6];
    uint8_t *Device_Name;
} gap_msg_peripheral_modes_enter_param_t;

typedef struct gap_msg_peripheral_modes_enter_result_s {
    gap_msg_status_t status;  //0:成功 other:失败 
} gap_msg_peripheral_modes_enter_result_t;

// GAP_MSG_PERIPHERAL_MODES_EXIT
typedef struct gap_msg_peripheral_modes_exit_param_s {
    uint8_t peripheral_handle;
} gap_msg_peripheral_modes_exit_param_t;

typedef struct gap_msg_peripheral_modes_exit_result_s {
    gap_msg_status_t status;  //0:成功 other:失败 
} gap_msg_peripheral_modes_exit_result_t;

typedef union gap_msg_param_u {
    gap_msg_peripheral_modes_enter_param_t peripheral_modes_enter;
    gap_msg_peripheral_modes_exit_param_t peripheral_modes_exit;
} gap_msg_param_t;

typedef union gap_msg_result_u {
    gap_msg_peripheral_modes_enter_result_t peripheral_modes_enter;
    gap_msg_peripheral_modes_exit_result_t peripheral_modes_exit;
} gap_msg_result_t;

typedef void (*gap_msg_cb_t)(void *cb_param, gap_msg_result_t *result);

typedef struct gap_msg_node_s {
    struct node_s *next;
    gap_msg_id_t id;
    gap_msg_param_t param;
    gap_msg_cb_t cb;
    void *cb_param;
} gap_msg_node_t;

#endif  // _GAP_MESSAGES_H