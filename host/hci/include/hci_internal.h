#ifndef _HCI_INTERNAL_H_
#define _HCI_INTERNAL_H_

#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include "hci_common.h"
#include "hci_transport_ui.h"

#define HCI_RECEIVE_BUFFER_SIZE  (3+255) // 取EVENT、ACL、SCO、ISO中的最大值
#define HCI_SEND_BUFFER_SIZE  (3+255)  // 取CMD、ACL、SCO、ISO中的最大值

typedef enum hci_state_e {
    HCI_STATE_INITIALIZING,
    HCI_STATE_OPENED,
} hci_state_t;

typedef struct hci_context_s {
    hci_state_t state;
    uint8_t BD_ADDR[6];
    uint8_t Num_HCI_Command_Packets;  // cmd flow control
    uint16_t ACL_Data_Packet_Length;
    uint8_t Total_Num_LE_ACL_Data_Packets;  // acl flow controller
    uint16_t ISO_Data_Packet_Length;
    uint8_t Total_Num_ISO_Data_Packets;  // iso flow controller
    uint8_t reveive_buffer[HCI_TRANSPORT_HEADER_LEN+HCI_RECEIVE_BUFFER_SIZE+HCI_TRANSPORT_TAIL_LEN];
    uint8_t send_buffer[HCI_TRANSPORT_HEADER_LEN+HCI_SEND_BUFFER_SIZE+HCI_TRANSPORT_TAIL_LEN];
    node_t *connection_resource_list;
    uint8_t send_ready;
    node_t *cmd_list;
    hci_cmd_send_node_t *cmd_in_process;
    node_t *acl_list;
    hci_acl_send_node_t *acl_in_process;
    node_t *handler_list;
    hci_evt_param_t evt_param;
    hci_transport_t *transport;
} hci_context_t;

extern hci_context_t hci_context;

hci_connection_resource_t *hci_connection_resource_get(uint16_t Connection_Handle);
void hci_connection_resource_release(uint16_t Connection_Handle);
hci_connection_resource_t *hci_connection_resource_alloc(void);
void hci_call_events_handler(uint8_t event_id, void *param);
void hci_cmd_send_completed(hci_event_packet_t *packet);
void hci_try_to_send_next_cmd(void);
void hci_try_to_send_next_acl(void);

#endif  // _HCI_INTERNAL_H_