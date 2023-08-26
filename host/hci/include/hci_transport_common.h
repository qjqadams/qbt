#ifndef _HCI_TRANSPORT_COMMON_H
#define _HCI_TRANSPORT_COMMON_H

#include <stdint.h>
#include "hci_event_packet.h"
#include "hci_acl_packet.h"
#include "hci_cmd_packet.h"

typedef void (*hci_transport_event_handle_t)(hci_event_packet_t *event_packet);
typedef void (*hci_transport_acl_handle_t)(hci_acl_packet_t *acl_packet);
typedef void (*hci_transport_sent_cb_t)(void *param);

typedef enum hci_transport_packet_type_e {
    HCI_TRANSPORT_PACKET_CMD,
    HCI_TRANSPORT_PACKET_ACL,
} hci_transport_packet_type_t;

typedef struct hci_transport_s {
    uint8_t *(*send_buffer_get)(void);
    uint16_t (*send_buffer_len_get)(void);
    uint16_t (*receive_buffer_len_get)(void);
    void (*packet_send)(hci_transport_packet_type_t packet_type, uint8_t *packet, hci_transport_sent_cb_t sent_cb, void *param);
    void (*init)(hci_transport_event_handle_t event_handle, hci_transport_acl_handle_t acl_handle);
} hci_transport_t;

#endif  // _HCI_TRANSPORT_COMMON_H