#ifndef _HCI_EVENTS_H
#define _HCI_EVENTS_H

#include "hci_event_packet.h"

typedef enum hci_event_id_u {
    HCI_EVT_OPENED,
    HCI_EVT_EVENT_PACKET_RECEIVED,
    HCI_EVT_ACL_PACKET_RECEIVED,
} hci_event_id_t;

typedef struct hci_evt_opened_param_s {
    uint16_t acl_max_len;
} hci_evt_opened_param_t;

// HCI_EVT_EVENT_PACKET_RECEIVED
typedef hci_event_packet_t hci_evt_event_packet_received_param_t;

#endif  // _HCI_EVENTS_H