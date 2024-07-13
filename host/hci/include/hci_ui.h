#ifndef _HCI_UI_H
#define _HCI_UI_H

#include "hci_common.h"
#include "hci_cmd_packet.h"
#include "hci_acl_packet.h"

void hci_packet_retain(uint8_t *packet);
void hci_packet_release(uint8_t *packet);
hci_cmd_packet_t *hci_cmd_send_buffer_get(void);
hci_acl_packet_t *hci_acl_send_buffer_get(void);
uint16_t hci_acl_max_len_get(void);
void hci_cmd_packet_send(hci_cmd_packet_t *cmd_packet);
void hci_acl_packet_send(hci_acl_packet_t *acl_packet);
void hci_cmd_can_send_notification_add(hci_can_send_notification_node_t *notification_node);
void hci_acl_can_send_notification_add(hci_can_send_notification_node_t *notification_node, uint8_t add_to_tail);
uint8_t hci_events_handler_register(hci_events_handler_node_t *handler_node);
uint8_t hci_events_handler_unregister(hci_events_handler_node_t *handler_node);
void hci_init(transport_type_t transport_type);

#endif  // _HCI_UI_H