#ifndef _HCI_ISO_PACKET_H
#define _HCI_ISO_PACKET_H

#include <stdint.h>

// iso packet
typedef struct hci_iso_packet_header_s {
    uint16_t Connection_Handle: 12;
    uint16_t PB: 2;
    uint16_t TS: 1;
    uint16_t :1;
    uint32_t ISO_Data_Load_Length: 30;
    uint32_t :2;
} __attribute__((packed)) hci_iso_packet_header_t;

typedef struct hci_iso_packet_s {
    hci_iso_packet_header_t header;
    uint8_t ISO_Data_Load[1];
} __attribute__((packed)) hci_iso_packet_t;

#endif //_HCI_ISO_PACKET_H