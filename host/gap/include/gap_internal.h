#ifndef _GAP_INTERNAL_H_
#define _GAP_INTERNAL_H_

#include "port_ui.h"
#include "hci_ui.h"
#include "gap_common.h"

typedef enum gap_state_e {
    GAP_STATE_INITIALIZING,
    GAP_STATE_OPENED,
} gap_state_t;

typedef union gap_tmp_data_s {
    uint8_t Advertising_Data[251];
    HCI_LE_Connection_Complete_t HCI_LE_Connection_Complete;
    HCI_LE_Enhanced_Connection_Complete_v1_t HCI_LE_Enhanced_Connection_Complete_v1;
    HCI_LE_Enhanced_Connection_Complete_v2_t HCI_LE_Enhanced_Connection_Complete_v2;
    HCI_LE_Meta_event_t HCI_LE_Meta_event;
} gap_tmp_data_t;

typedef struct gap_context_s {
    gap_state_t state;
    uint8_t public_device_address[6];
    uint8_t next_advertising_handle;
    hci_cmd_send_node_t hci_cmd_send_node;
    hci_evt_handler_node_t hci_evt_handler_node;
    node_t *req_list;
    gap_req_node_t *req_in_process;
    gap_req_result_t req_result;
    node_t *evt_handler_list;
    gap_evt_param_t evt_param;
    node_t *peripheral_list;
    gap_tmp_data_t tmp_data;
} gap_context_t;

extern gap_context_t gap_context;

gap_peripheral_context_t *gap_peripheral_context_get(gap_handle_t peripheral_handle);
gap_peripheral_context_t *gap_peripheral_context_get_by_connection_handle(uint16_t Connection_Handle);
gap_peripheral_context_t *gap_peripheral_context_get_by_advertising_handle(uint8_t Advertising_Handle);
void gap_req_completed(gap_req_result_t *result);
void gap_hci_cmd_sent_cb(hci_event_packet_t *packet, void *original_param);
void gap_try_to_process_next_req(void);
void gap_call_evt_handler(gap_evt_id_t event_id, void *param);
uint8_t gap_advertising_handle_assignment(void);

#endif  // _GAP_INTERNAL_H_