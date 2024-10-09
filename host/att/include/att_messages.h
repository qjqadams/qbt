#ifndef _ATT_MESSAGES_H
#define _ATT_MESSAGES_H

#include <stdlib.h>
#include "list_ui.h"
#include "att_pdu.h"

typedef enum att_msg_id_u {
    ATT_MSG_SERVER_NOTIFICATION,
    ATT_MSG_SERVER_INDICATION,
} att_msg_id_t;

typedef enum att_msg_status_u {
    ATT_MSG_STATUS_SUCCEEDED,
} att_msg_status_t;

// ATT_MSG_SERVER_NOTIFICATION
typedef struct att_msg_server_notification_param_s {
    uint16_t Attribute_Handle;
} att_msg_server_notification_param_t;

typedef struct att_msg_server_notification_result_s {
    att_msg_status_t status;  //0:成功 other:失败 
} att_msg_server_notification_result_t;

// ATT_MSG_SERVER_INDICATION
typedef struct att_msg_server_indication_param_s {
    uint16_t Attribute_Handle;
} att_msg_server_indication_param_t;

typedef struct att_msg_server_indication_result_s {
    att_msg_status_t status;  //0:成功 other:失败 
} att_msg_server_indication_result_t;

typedef union att_msg_param_u {
    att_msg_server_notification_param_t server_notification;
    att_msg_server_indication_param_t server_indication;
} att_msg_param_t;

typedef union att_msg_result_u {
    att_msg_server_notification_result_t server_notification;
    att_msg_server_indication_result_t server_indication;
} att_msg_result_t;

typedef void (*att_msg_cb_t)(void *cb_param, att_msg_result_t *result);

typedef struct att_msg_node_s {
    struct node_s *next;
    att_msg_id_t id;
    att_msg_param_t param;
    att_msg_cb_t cb;
    void *cb_param;
} att_msg_node_t;

#endif  // _ATT_MESSAGES_H