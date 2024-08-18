#ifndef _ATT_COMMON_H
#define _ATT_COMMON_H

#include <stdint.h>
#include "uuid_ui.h"
#include "hci_ui.h"
#include "gap_ui.h"
#include "l2cap_ui.h"
#include "att_events.h"

// The default key size is 16 bytes.
// By default, no authorization is required for attributes.
#define ATT_PERMISSIONS_READABLE  (0x01)
#define ATT_PERMISSIONS_WRITEABLE  (0x02)
#define ATT_PERMISSIONS_NOTIFICATION  (0x04)
#define ATT_PERMISSIONS_INDICATION  (0x08)
#define ATT_PERMISSIONS_AUTHENTICATION (0x10)
#define ATT_PERMISSIONS_ENCRYPTION (0x20)
#define ATT_PERMISSIONS_AUTHORIZATION  (0X40)
// mask bit
#define ATT_PERMISSIONS_READABLE_MASK  (0x1)
#define ATT_PERMISSIONS_WRITEABLE_MASK  (0x2)
#define ATT_PERMISSIONS_ENCRYPTION_MASK  (0x4)
#define ATT_PERMISSIONS_AUTHENTICATION_MASK  (0x8)
#define ATT_PERMISSIONS_AUTHORIZATION_MASK  (0X10)

#define ATT_MTU_DEFAULT  (23)
#define ATT_CHANNEL_MTU  (256)
#define EATT_BEARER_NUM  (4)

#define ATT_ATTRIBUTE_MAX_HANDLE  (256)
#define ATT_GROUP_TYPE_MAX_NUM  (8)

typedef void (*att_attribute_changed_cb)(uint16_t att_handle, void *param);

typedef struct att_attribute_s {
    uuid16_t type;
    uint8_t permissions;
    uint8_t value_len;
    uint8_t *value;
    att_attribute_changed_cb changed_cb;
    void *cb_param;
} __attribute__((packed)) att_attribute_t;

typedef struct att_db_info_u {
    att_attribute_t data_base[ATT_ATTRIBUTE_MAX_HANDLE + 1];
    uint16_t cur_max_handle;
    uuid16_t group_type[ATT_GROUP_TYPE_MAX_NUM];
    uint16_t group_type_num;
} att_db_info_t;

typedef enum att_bearer_type_e {
    ATT_BEARER_NULL,
    ATT_BEARER_ENHANCED,
    ATT_BEARER_UNENHANCED,
} att_bearer_type_t;

typedef enum att_server_state_e {
    ATT_SERVER_STATE_IDLE,
    ATT_SERVER_STATE_TRANSACTION_ONGOING,
} att_server_state_t;

typedef enum att_server_ind_e {
    ATT_SERVER_IND_PDU_RECEIVED,
    ATT_SERVER_IND_CAN_SEND_NOW,
} att_server_indication_t;

typedef struct att_server_ind_pdu_received_s {
    att_pdu_t *att_pdu;
    uint16_t att_pdu_len;
} att_server_ind_pdu_received_t;

typedef struct att_server_ind_can_send_now_param_s {
    att_pdu_t *receive_pdu;
    uint16_t receive_pdu_len;
} att_server_ind_can_send_now_param_t;

typedef union att_server_ind_param_s {
    att_server_ind_pdu_received_t pdu_received;
    att_server_ind_can_send_now_param_t l2cap_can_send_now;
} att_server_ind_param_t;

typedef void (*att_notification_cb_t)(void *param);

typedef struct att_bearer_s att_bearer_t;

typedef struct att_can_send_notification_internal_node_s {
    struct node_s *next;
    att_bearer_t *bearer;
    att_notification_cb_t cb;
    void *param;
} att_can_send_notification_internal_node_t;

typedef struct att_bearer_s {
    att_bearer_type_t bearer_type;
    uint8_t receive_buffer[ATT_CHANNEL_MTU];
    uint8_t send_buffer[ATT_CHANNEL_MTU];
    uint8_t send_ready;  // busy: Data is being sent
    uint8_t can_send_cb_ready;  // busy: notification_cb_t is being called
    l2cap_channel_node_t channel;
    node_t *can_send_notification_list;
    uint16_t mtu;

    fsm_t server_fsm;
    // att_server_state_context_t state_context;
    att_server_ind_param_t server_ind_param;
    att_can_send_notification_internal_node_t server_notification_node;
} att_bearer_t;

typedef struct att_context_s {
    uint8_t gap_handle;
    gap_role_type_t gap_role;
    att_db_info_t att_db_info;
    att_bearer_t eatt_bearers[EATT_BEARER_NUM];
    att_bearer_t att_bearer;
    hci_events_handler_node_t hci_events_handler_node;
    gap_events_handler_node_t gap_events_handler_node;
} att_context_t;

typedef void (*att_events_handle_t)(uint16_t event_id, void *param);

typedef struct att_events_handler_node_s {
    struct node_s *next;
    att_events_handle_t handle;
} att_events_handler_node_t;

typedef void (*att_notification_cb_t)(void *param);

typedef struct att_can_send_notification_node_s {
    struct node_s *next;
    uint8_t att_handle;
    att_bearer_type_t type;
    att_notification_cb_t cb;
    void *param;
} att_can_send_notification_node_t;

#endif  // _ATT_COMMON_H