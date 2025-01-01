#ifndef _HCI_COMMON_H
#define _HCI_COMMON_H

#include "list_ui.h"
#include "hci_events.h"
#include "hci_cmd_packet.h"
#include "hci_acl_packet.h"

typedef enum transport_type_e {
    TRANSPORT_H4,
    TRANSPORT_H5,
} transport_type_t;


// =====================================================
// send_req相关定义
// =====================================================
typedef void (*hci_cmd_sent_cb_t)(hci_event_packet_t *packet, void *original_param);

typedef struct hci_cmd_send_req_s {
    struct node_s *next;
    void *original_param;
    hci_cmd_packet_t packet;
    hci_cmd_sent_cb_t cb;
} hci_cmd_send_node_t;

typedef void (*hci_acl_cb_t)(void *original_param);

typedef struct hci_acl_send_req_s {
    struct node_s *next;
    void *original_param;
    hci_acl_packet_0_t packet;
    hci_acl_cb_t cb;
} hci_acl_send_node_t;


// =====================================================
// 新建连接需要的一些资源
// =====================================================
typedef struct hci_connection_resource_s {
    struct node_s *next;
    uint8_t is_valid;
    // TODO：ISO or ACL?
    uint16_t Connection_Handle;
    uint8_t Num_Data_Packets_Can_Send;  // 用于acl或iso流控，acl和iso连接都有Connection_Handle
} hci_connection_resource_t;


// =====================================================
// 事件
// =====================================================
typedef void (*hci_events_handle_t)(hci_event_id_t event_id, void *event_param, void *original_param);

typedef struct hci_events_handler_node_s {
    struct node_s *next;
    void *original_param;
    hci_events_handle_t handle;
} hci_events_handler_node_t;

#endif  // _HCI_COMMON_H