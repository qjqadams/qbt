#ifndef _HCI_ACL_PACKET_H
#define _HCI_ACL_PACKET_H

#include <stdint.h>

// acl packet
typedef struct hci_acl_packet_header_s {
    uint16_t Handle: 12;
    uint16_t PB: 2;
    uint16_t BC: 2;
    uint16_t Data_Total_Length;
} __attribute__((packed)) hci_acl_packet_header_t;

typedef struct hci_acl_packet_s {
    hci_acl_packet_header_t header;
    uint8_t Data[1];
} __attribute__((packed)) hci_acl_packet_t;

typedef struct hci_acl_packet_0_s {
    hci_acl_packet_header_t header;
    uint8_t *Data;
} __attribute__((packed)) hci_acl_packet_0_t;

#endif //_HCI_ACL_PACKET_H