#ifndef _HCI_TRANSPORT_COMMON_H
#define _HCI_TRANSPORT_COMMON_H

#include <stdint.h>
#include "hci_event_packet.h"
#include "hci_acl_packet.h"
#include "hci_cmd_packet.h"

typedef void (*hci_transport_event_handle_t)(hci_event_packet_t *event_packet);
typedef void (*hci_transport_acl_handle_t)(hci_acl_packet_t *acl_packet);
typedef void (*hci_transport_cmd_sent_cb_t)(void);

typedef struct hci_transport_s {
    uint8_t *(*send_buffer_get)(void);
    uint16_t (*send_buffer_len_get)(void);
    void (*cmd_send)(hci_cmd_packet_t *cmd_packet, uint16_t cmd_len, hci_transport_cmd_sent_cb_t sent_cb);
    void (*init)(hci_transport_event_handle_t event_handle, hci_transport_acl_handle_t acl_handle);
} hci_transport_t;

#endif  // _HCI_TRANSPORT_COMMON_H