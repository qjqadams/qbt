#ifndef _SM_INTERNAL_H_
#define _SM_INTERNAL_H_

#include "hci_ui.h"
#include "sm_common.h"
#include "sm_cmd.h"
#include "ecc.h"
#include "ecc_dh.h"
#include "bt_crypto_ui.h"
#include "byte_order_ui.h"

extern uint8_t SM_Local_IR_Inv[16];
extern uint8_t SM_Local_ER_Inv[16];
extern uint8_t SM_Local_IRK_Inv[16];
extern uint8_t SM_Local_Private_Key_Inv[32];
extern uint8_t SM_Local_Public_Key_Inv[64];

typedef struct sm_context_s {
    node_t *resource_list;
    node_t *evt_handler_list;
    sm_evt_param_t evt_param;
    hci_evt_handler_node_t hci_evt_handler;
    gap_evt_handler_node_t gap_evt_handler;

} sm_context_t;

extern sm_context_t sm_context;

sm_connection_resource_t *sm_connection_resource_get(gap_handle_t gap_handle);
void sm_hci_evt_handle(hci_evt_id_t evt_id, hci_evt_param_t *evt_param, void *original_param);
void sm_gap_evt_handle(gap_evt_id_t evt_id, gap_evt_param_t *evt_param, void *original_param);
void sm_l2cap_channel_connected_cb(void *original_param, uint16_t send_mtu, uint16_t receive_mtu);
void sm_l2cap_channel_received_cb(void *original_param, uint8_t *data, uint16_t data_len);

#endif  // _SM_INTERNAL_H_