#ifndef _ATT_INTERNAL_H_
#define _ATT_INTERNAL_H_

#include "att_common.h"

typedef struct att_attribute_s {
    uuid16_t type;
    uint8_t permissions;
    uint16_t value_len;
    uint8_t *value;
    uint16_t max_variable_len;  // 0：固定长度  other：最大可变长度
    att_attribute_update_cb_t update_cb;
    void *cb_param;
} __attribute__((packed)) att_attribute_t;

typedef struct att_db_info_u {
    att_attribute_t data_base[ATT_ATTRIBUTE_MAX_HANDLE + 1];
    uint16_t cur_max_handle;
    uuid16_t group_type[ATT_GROUP_TYPE_MAX_NUM];
    uint16_t group_type_num;
} att_db_info_t;

typedef struct att_context_s {
    att_db_info_t att_db_info;
    node_t *bearer_list;
    node_t *req_list;
    node_t *evt_handler_list;
    // hci_evt_handler_node_t hci_evt_handler_node;
    // gap_evt_handler_node_t gap_evt_handler_node;
    att_evt_param_t evt_param;
    l2cap_req_node_t l2cap_req_node;
} att_context_t;

extern att_context_t att_context;

att_bearer_node_t *att_bearer_get(att_bearer_handle_t bearer_handle);
void att_bearer_req_completed(att_bearer_node_t *bearer, att_pdu_t *pdu);
void att_bearer_try_to_process_next_req(att_bearer_node_t *bearer);
void att_l2cap_channel_connected_cb(void *original_param, uint16_t send_mtu, uint16_t receive_mtu);
void att_l2cap_channel_received_cb(void *original_param, uint8_t *data, uint16_t data_len);
void att_call_evt_handler(att_evt_id_t evt_id, void *param);

uint8_t att_attribute_is_group_handle(uuid16_t group_handle);
uint8_t att_attribute_permissions_get(uint16_t Attribute_Handle);
uuid16_t att_attribute_type_get(uint16_t Attribute_Handle);
uint8_t att_attribute_group_end_get(uint16_t group_handle, uint16_t *group_end);
uint8_t att_attribute_find_by_group_type(uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Group_Type, uint16_t *group_start, uint16_t *group_end);
uint8_t att_attribute_find_by_type(uint16_t Starting_Handle, uint16_t Ending_Handle, uuid16_t Attribute_Type, uint16_t *Attribute_Handle);
uint8_t att_attribute_find(uint16_t Starting_Handle, uint16_t Ending_Handle, uint16_t *Attribute_Handle);
att_attribute_t *att_attribute_get(uint16_t Attribute_Handle);

#endif  // _ATT_INTERNAL_H_