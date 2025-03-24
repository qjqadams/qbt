#ifndef _ATT_COMMON_H
#define _ATT_COMMON_H

#include <stdint.h>
#include "uuid_ui.h"
#include "gap_ui.h"
#include "l2cap_ui.h"
#include "att_req.h"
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

#define ATT_ATTRIBUTE_HANDLE_MIN  (0x0001)
#define ATT_ATTRIBUTE_HANDLE_MAX  (0xFFFF)

#define ATT_MTU_DEFAULT  (23)
#define ATT_CHANNEL_MTU  (255)
#define EATT_BEARER_NUM  (4)

#define ATT_ATTRIBUTE_MAX_HANDLE  (256)
#define ATT_GROUP_TYPE_MAX_NUM  (8)

typedef void (*att_attribute_updated_cb_t)(gap_handle_t gap_handle, uint16_t Attribute_Handle, uint8_t *value, uint16_t value_len, void *original_param, uint8_t by_local);

typedef enum att_bearer_type_e {
    ATT_BEARER_ENHANCED,
    ATT_BEARER_UNENHANCED,
} att_bearer_type_t;

typedef enum att_server_state_e {
    ATT_SERVER_CLOSED,
    ATT_SERVER_OPENED,
    // ATT_SERVER_STATE_TRANSACTION_ONGOING,
} att_server_state_t;

typedef enum att_client_state_e {
    ATT_CLIENT_CLOSED,
    ATT_CLIENT_OPENED,
    ATT_CLIENT_STATE_TRANSACTION_ONGOING,
} att_client_state_t;

typedef struct att_bearer_s {
    struct node_s *next;
    att_bearer_type_t bearer_type;
    l2cap_channel_node_t channel;
    l2cap_channel_handle_t channel_handle;
    uint8_t send_mtu;
    uint8_t receive_mtu;
    uint8_t mtu;
    att_server_state_t server_state;
    att_client_state_t client_state;
    uint8_t server_send_buffer[ATT_CHANNEL_MTU];
    uint8_t client_send_buffer[ATT_CHANNEL_MTU];
    l2cap_req_node_t server_l2cap_req_node;
    l2cap_req_node_t client_l2cap_req_node;
    node_t *req_list;
    att_req_t *req_in_process;
} att_bearer_t;

typedef struct att_connection_resource_s {
    node_t *next;
    gap_handle_t gap_handle;
    att_bearer_t bearer;
    // TODO: att_bearer_t enhanced_bearer;
} att_connection_resource_t;

#endif  // _ATT_COMMON_H
