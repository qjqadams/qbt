#ifndef _HCI_COMMON_H
#define _HCI_COMMON_H

typedef void (*hcI_handle_t)(uint8_t *packet);

typedef enum transport_type_e {
    TRANSPORT_H4,
    TRANSPORT_H5,
} transport_type_t;

typedef struct hci_handler_node_s {
    struct node_s *next;
    uint8_t event_code;
    hcI_handle_t handle;
} hci_handler_node_t;

#endif //_HCI_COMMON_H