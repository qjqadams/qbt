#ifndef _ATT_EVENTS_H
#define _ATT_EVENTS_H

#include "att_pdu.h"

typedef enum att_event_id_u {
    ATT_EVT_BEARER_CONNECTED,
    ATT_EVT_PDU_RECEIVED,
} att_event_id_t;

// ATT_EVT_BEARER_CONNECTED
typedef struct att_bearer_connected_param_s {
    uint16_t Connection_Handle;
    uint8_t Channel_ID;
} att_bearer_connected_param_t;

// ATT_EVT_PDU_RECEIVED,
typedef struct att_pdu_received_param_s {
    uint16_t Connection_Handle;
    uint16_t Channel_ID;
    uint16_t pdu_len;
    att_pdu_t *att_pdu;
} att_pdu_received_param_t;

#endif  // _ATT_EVENTS_H