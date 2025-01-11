#ifndef _HCI_UI_H
#define _HCI_UI_H

#include "hci_common.h"

void hci_cmd_send_req(hci_cmd_send_node_t *node);
void hci_acl_send_req(hci_acl_send_node_t *node);
uint8_t hci_evt_handler_register(hci_evt_handler_node_t *handler_node);
uint8_t hci_evt_handler_unregister(hci_evt_handler_node_t *handler_node);
void hci_connection_resource_add(hci_connection_resource_t *resource);
void hci_init(transport_type_t transport_type);

#endif  // _HCI_UI_H