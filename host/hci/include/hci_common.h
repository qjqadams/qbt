#ifndef _HCI_COMMON_H
#define _HCI_COMMON_H

#include "list_ui.h"
#include "hci_events.h"

typedef enum transport_type_e {
    TRANSPORT_H4,
    TRANSPORT_H5,
} transport_type_t;

typedef enum hci_send_data_type_e {
    HCI_SEND_DATA_CMD,
    HCI_SEND_DATA_ACL,
} hci_send_data_type_t;

typedef void (*hci_events_handle_t)(hci_event_id_t event_id, void *event_param, void *original_param);

typedef struct hci_events_handler_node_s {
    struct node_s *next;
    void *original_param;
    hci_events_handle_t handle;
} hci_events_handler_node_t;

typedef void (*hci_notification_cb_t)(void *param);

typedef struct hci_can_send_notification_node_s {
    struct node_s *next;
    hci_send_data_type_t type;
    uint16_t Connection_Handle;  // only type=HCI_SEND_DATA_ACL valid
    hci_notification_cb_t cb;
    void *param;
} hci_can_send_notification_node_t;

#endif  // _HCI_COMMON_H