#ifndef _HCI_UI_H
#define _HCI_UI_H

#include <stdint.h>
#include "hci_common.h"

uint8_t hci_event_handler_register(hci_handler_node_t *handler_node);
void *hci_send_bufer_get(void);
uint16_t hci_send_buffer_len_get(void);
void hci_init(transport_type_t transport_type);

#endif //_HCI_UI_H