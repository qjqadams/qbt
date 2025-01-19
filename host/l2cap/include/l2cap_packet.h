#ifndef _L2CAP_PACKET_H
#define _L2CAP_PACKET_H

// CONNECTION-ORIENTED CHANNELS IN BASIC L2CAP MODE
typedef struct l2cap_b_frame_header_s {
    uint16_t PDU_Length;
    uint16_t Channel_ID;
} __attribute__((packed)) l2cap_b_frame_header_t;

typedef struct l2cap_b_frame_packet_s {
    l2cap_b_frame_header_t header;
    uint8_t Information_Payload[];
} __attribute__((packed)) l2cap_b_frame_packet_t;

// CONNECTIONLESS DATA CHANNEL IN BASIC L2CAP MODE


// CONNECTION-ORIENTED CHANNEL IN RETRANSMISSION/FLOW CONTROL/STREAMING MODES


// CONNECTION-ORIENTED CHANNELS IN LE CREDIT BASED FLOW CONTROL MODE AND ENHANCED CREDIT BASED FLOW CONTROL MODE
typedef struct l2cap_k_frame_header_s {
    uint16_t PDU_Length;
    uint16_t Channel_ID;
    uint16_t L2CAP_SDU_Length;
} __attribute__((packed)) l2cap_k_frame_header_t;

typedef struct l2cap_k_frame_packet_s {
    l2cap_k_frame_header_t header;
    uint8_t Information_Payload[];
} __attribute__((packed)) l2cap_k_frame_packet_t;

typedef union l2cap_frame_packet_u {
    l2cap_b_frame_packet_t b;
    l2cap_k_frame_packet_t k;
} __attribute__((packed)) l2cap_frame_packet_t;

#endif  // _L2CAP_PACKET_H