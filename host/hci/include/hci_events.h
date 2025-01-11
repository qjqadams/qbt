#ifndef _HCI_EVENTS_H
#define _HCI_EVENTS_H

#include "hci_event_packet.h"
#include "hci_acl_packet.h"

typedef enum hci_evt_id_u {
    HCI_EVT_OPENED,
    HCI_EVT_EVENT_PACKET_RECEIVED,
    HCI_EVT_ACL_PACKET_RECEIVED,
} hci_evt_id_t;

typedef union hci_evt_param_u hci_evt_param_t;

typedef void (*hci_evt_handle_t)(hci_evt_id_t evt_id, hci_evt_param_t *evt_param, void *original_param);

typedef struct hci_evt_handler_node_s {
    struct node_s *next;
    void *original_param;
    hci_evt_handle_t handle;
} hci_evt_handler_node_t;

// HCI_EVT_OPENED
typedef struct hci_evt_opened_param_s {
    uint8_t public_device_address[6];
    uint16_t acl_max_len;
    uint16_t iso_max_len;
} hci_evt_opened_param_t;

// HCI_EVT_EVENT_PACKET_RECEIVED
typedef hci_event_packet_t hci_evt_event_packet_received_param_t;

// HCI_EVT_ACL_PACKET_RECEIVED
typedef hci_acl_packet_t hci_evt_acl_packet_received_param_t;

typedef union hci_evt_param_u {
    hci_evt_opened_param_t opened;
    hci_evt_event_packet_received_param_t event_packet_received;
    hci_evt_acl_packet_received_param_t acl_packet_received;
} hci_evt_param_t;

#endif  // _HCI_EVENTS_H