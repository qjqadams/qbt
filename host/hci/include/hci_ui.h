#ifndef _HCI_UI_H
#define _HCI_UI_H

#include "hci_common.h"

void hci_cmd_send_req(hci_cmd_send_node_t *node);
void hci_acl_send_req(hci_acl_send_node_t *node);
uint8_t hci_events_handler_register(hci_events_handler_node_t *handler_node);
uint8_t hci_events_handler_unregister(hci_events_handler_node_t *handler_node);
hci_connection_resource_t *hci_connection_resource_alloc(void);
void hci_init(transport_type_t transport_type);

#endif  // _HCI_UI_H