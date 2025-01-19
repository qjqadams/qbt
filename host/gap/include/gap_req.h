#ifndef _GAP_REQ_H
#define _GAP_REQ_H

#include <stdlib.h>
#include "list_ui.h"
#include "gap_modes.h"

#define GAP_DEVICE_NAME_MAX_SIZE  (32)
#define GAP_ADVERTISING_DATA_MAX_LEN  (32)

typedef void *gap_handle_t;

typedef enum gap_req_id_u {
    GAP_REQ_PERIPHERAL_MODES_ENTER,
    GAP_REQ_PERIPHERAL_MODES_EXIT,
} gap_req_id_t;

typedef enum gap_req_status_u {
    GAP_REQ_STATUS_SUCCEEDED,
    GAP_REQ_STATUS_REQ_INVALID,
    GAP_REQ_STATUS_HCI_COMMAND_FAILED,
} gap_req_status_t;

typedef enum gap_address_generation_mode_e {
    GAP_ADDRESS_GENERATION_MODE_PUBLIC,
    GAP_ADDRESS_GENERATION_MODE_RANDOM,
    GAP_ADDRESS_GENERATION_MODE_RESOLVABLE_PRIVATE,
} gap_address_generation_mode_t;

// GAP_REQ_PERIPHERAL_MODES_ENTER
typedef struct gap_req_peripheral_modes_enter_param_s {
    gap_handle_t peripheral_handle;
    gap_peripheral_modes_t peripheral_modes;
    gap_address_generation_mode_t generation_mode;
    uint8_t random_address_to_use[6];
    uint8_t Device_Name[GAP_DEVICE_NAME_MAX_SIZE];
    uint8_t *Additional_Advertising_Data;  // 上层额外添加的
    uint8_t Additional_Advertising_Data_Len;
} gap_req_peripheral_modes_enter_param_t;

typedef struct gap_req_peripheral_modes_enter_result_s {
    gap_handle_t peripheral_handle;
} gap_req_peripheral_modes_enter_result_param_t;

// GAP_REQ_PERIPHERAL_MODES_EXIT
typedef struct gap_req_peripheral_modes_exit_param_s {
    gap_handle_t peripheral_handle;
} gap_req_peripheral_modes_exit_param_t;

typedef struct gap_req_peripheral_modes_exit_result_s {
    gap_handle_t peripheral_handle;
} gap_req_peripheral_modes_exit_result_param_t;

typedef union gap_req_param_u {
    gap_req_peripheral_modes_enter_param_t peripheral_modes_enter;
    gap_req_peripheral_modes_exit_param_t peripheral_modes_exit;
} gap_req_param_t;

typedef union gap_req_result_u {
    gap_req_peripheral_modes_enter_result_param_t peripheral_modes_enter;
    gap_req_peripheral_modes_exit_result_param_t peripheral_modes_exit;
} gap_req_result_param_t;

typedef struct gap_req_result_s {
    gap_req_id_t id;
    gap_req_status_t status;
    gap_req_result_param_t param;
} gap_req_result_t;

typedef void (*gap_req_cb_t)(void *original_param, gap_req_result_t *result);

typedef struct gap_req_node_s {
    struct node_s *next;
    gap_req_id_t id;
    gap_req_param_t param;
    gap_req_cb_t cb;
    void *original_param;
} gap_req_node_t;

typedef union gap_req_context_u {
    uint8_t data0[sizeof(HCI_LE_Set_Extended_Advertising_Data_t) + GAP_ADVERTISING_DATA_MAX_LEN];
    uint8_t data1[sizeof(HCI_LE_Set_Extended_Advertising_Enable_t) + sizeof(HCI_LE_Set_Extended_Advertising_Enable_Set_t)];
    HCI_LE_Set_Extended_Advertising_Parameters_v1_t HCI_LE_Set_Extended_Advertising_Parameters_v1; 
    HCI_LE_Set_Extended_Advertising_Data_t HCI_LE_Set_Extended_Advertising_Data;
    HCI_LE_Set_Extended_Advertising_Enable_t HCI_LE_Set_Extended_Advertising_Enable;
} gap_req_context_t;

#endif  // _GAP_REQ_H