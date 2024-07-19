#ifndef _HCI_TRANSPORT_COMMON_H
#define _HCI_TRANSPORT_COMMON_H

#include <stdint.h>
#include "hci_event_packet.h"
#include "hci_acl_packet.h"
#include "hci_cmd_packet.h"

typedef enum hci_transport_packet_type_e {
    HCI_TRANSPORT_PACKET_CMD,
    HCI_TRANSPORT_PACKET_ACL,
    HCI_TRANSPORT_PACKET_SCO,
    HCI_TRANSPORT_PACKET_EVENT,
    HCI_TRANSPORT_PACKET_ISO,
} hci_transport_packet_type_t;

typedef void (*hci_transport_event_handle_t)(hci_event_packet_t *event_packet);
typedef void (*hci_transport_acl_handle_t)(hci_acl_packet_t *acl_packet);
typedef void (*hci_transport_sent_cb_t)(void *param);
typedef void (*hci_transport_received_cb_t)(hci_transport_packet_type_t packet_type, void *param);

typedef struct hci_transport_s {
    void (*packet_receive)(uint8_t *packet, hci_transport_received_cb_t received_cb, void *param);
    void (*packet_send)(hci_transport_packet_type_t packet_type, uint8_t *packet, hci_transport_sent_cb_t sent_cb, void *param);
    void (*init)(void);
} hci_transport_t;

#endif  // _HCI_TRANSPORT_COMMON_H