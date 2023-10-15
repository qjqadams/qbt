#ifndef _HCI_COMMON_H
#define _HCI_COMMON_H

#include "list_ui.h"
#include "hci_events.h"

typedef enum transport_type_e {
    TRANSPORT_H4,
    TRANSPORT_H5,
} transport_type_t;

typedef void (*hci_events_handle_t)(uint16_t event_id, void *param);

typedef struct hci_events_handler_node_s {
    struct node_s *next;
    hci_events_handle_t handle;
} hci_events_handler_node_t;

typedef void (*hci_notification_cb_t)(void *param);

typedef struct hci_cmd_notification_node_s {
    struct node_s *next;
    hci_notification_cb_t cb;
    void *param;
} hci_cmd_notification_node_t;

typedef struct hci_acl_notification_node_s {
    struct node_s *next;
    uint16_t Connection_Handle;
    hci_notification_cb_t cb;
    void *param;
} hci_acl_notification_node_t;

#endif  // _HCI_COMMON_H