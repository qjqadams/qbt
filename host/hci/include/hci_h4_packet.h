#ifndef _HCI_H4_PACKET_H
#define _HCI_H4_PACKET_H

#include "hci_cmd_packet.h"
#include "hci_acl_packet.h"
#include "hci_event_packet.h"
#include "hci_iso_packet.h"

// h4 packet
typedef enum hci_h4_packet_type_e {
    HCI_H4_CMD_PACKET = 0x1,
    HCI_H4_ACL_PACKET = 0x2,
    HCI_H4_SCO_PACKET = 0x3,
    HCI_H4_EVENT_PACKET = 0x4,
    HCI_H4_ISO_PACKET = 0x5,
} hci_h4_packet_type_t;

typedef union hci_data_u {
    hci_cmd_packet_t cmd_packet;
    hci_acl_packet_t acl_packet;
    hci_event_packet_t event_packet;
    hci_iso_packet_t iso_packet;
} __attribute__((packed)) hci_data_t;

typedef struct hci_h4_packet_s {
    uint8_t packet_type;  // hci_h4_packet_type_t
    hci_data_t hci_data;
} __attribute__((packed)) hci_h4_packet_t;

#endif //_HCI_H4_PACKET_H