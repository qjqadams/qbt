#ifndef _L2CAP_EVENTS_H
#define _L2CAP_EVENTS_H

#include "l2cap_signaling_packet.h"

typedef enum l2cap_event_id_u {
    L2CAP_EVT_SIGNALING_PACKET_RECEIVED,
    L2CAP_EVT_PDU_RECEIVED,
} l2cap_event_id_t;

// L2CAP_EVT_SIGNALING_PACKET_RECEIVED
typedef struct l2cap_evt_signaling_packet_received_param_s {
    uint16_t Connection_Handle;
    l2cap_signaling_packet_t *signaling_packet;
} l2cap_evt_signaling_packet_received_param_t;


#endif  // _L2CAP_EVENTS_H