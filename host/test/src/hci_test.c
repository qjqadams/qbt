#include <stdio.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "port_ui.h"

#if 1  // 异步处理HCI_EVT_EVENT_PACKET_RECEIVED，测试hci receive buffer引用计数
static hci_events_handler_node_t hci_handler_node = {0};
static hci_can_send_notification_node_t hci_can_send_notification_node = {0};
static uint8_t test_cnt = 0;

static void hci_test_can_send_notification_cb(void *param);

static void hci_test_timeout_cb(void *param)
{
    hci_can_send_notification_node.cb = hci_test_can_send_notification_cb;
    hci_can_send_notification_node.param = NULL;
    hci_cmd_can_send_notification_add(&hci_can_send_notification_node);
}

static void hci_test_can_send_notification_cb(void *param)
{
    hci_cmd_packet_t *cmd_packet = NULL;

    cmd_packet = hci_cmd_send_buffer_get();
    cmd_packet->header.OpCode = HCI_READ_BD_ADDR_OPCODE;
    cmd_packet->header.Parameter_Total_Length = sizeof(HCI_Read_BD_ADDR_t);
    hci_cmd_packet_send(cmd_packet);
}

void hci_test_hci_packet_received_handle(void **params)
{
    hci_evt_event_packet_received_param_t *event_packet = params[0];
    HCI_Command_Complete_t *HCI_Command_Complete = NULL;

    if(event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
        HCI_Command_Complete = &event_packet->Event_Parameter.HCI_Command_Complete;
        DBG_IPRINTF("receive event: Num_HCI_Command_Packets=%x Command_Opcode=%x\n", 
            HCI_Command_Complete->Num_HCI_Command_Packets, HCI_Command_Complete->Command_Opcode);
        if(HCI_Command_Complete->Command_Opcode == HCI_READ_BD_ADDR_OPCODE) {
            uint8_t Status = HCI_Command_Complete->Return_Parameters.HCI_Read_BD_ADDR_Return.Status;
            uint8_t *BD_ADDR = HCI_Command_Complete->Return_Parameters.HCI_Read_BD_ADDR_Return.BD_ADDR;
            test_cnt++;
            DBG_IPRINTF("test_cnt=%x Status=%x HCI_READ_BD_ADDR_OPCODE: BD_ADDR=%x:%x:%x:%x:%x:%x\n", test_cnt, Status, BD_ADDR[5], BD_ADDR[4], BD_ADDR[3], BD_ADDR[2], BD_ADDR[1], BD_ADDR[0]);
            if(test_cnt < 10) {
                port_add_timer(1000, hci_test_timeout_cb, NULL);
            }
        }
    }
    hci_receive_packet_release();
}

static void hci_test_handle(hci_event_id_t event_id, void *event_param, void *original_param)
{
    if(event_id == HCI_EVT_OPENED) {
        port_add_timer(1000, hci_test_timeout_cb, NULL);
    }
    else if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        hci_receice_packet_retain();
        port_async_call_func(hci_test_hci_packet_received_handle, 1, &event_param);
    }
}

void hci_test(void)
{
    hci_init(TRANSPORT_H4);
    hci_handler_node.original_param = NULL;
    hci_handler_node.handle = hci_test_handle;
    if(!hci_events_handler_register(&hci_handler_node)) {
        DBG_IPRINTF("hci_events_handler_register failed!!!\n");
    }
    DBG_IPRINTF("hci_test finished!!!\n");
}
#elif 1  // 异步处理hci event，测试hci receive buffer引用计数

void hci_test_hci_packet_received_handle(void *param)
{
    port_add_timer(1000, hci_test_timeout_cb, NULL);
}

static void hci_test_handle(uint16_t event_id, void *event_param, void *original_param)
{

    if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        hci_packet_retain(event_param);
        port_async_call_func(hci_test_hci_packet_received_handle, 1, &event_param);
    }
}

void hci_test(void)
{
    hci_init(TRANSPORT_H4);
    hci_handler_node.original_param = NULL;
    hci_handler_node.handle = hci_test_handle;
    if(!hci_events_handler_register(&hci_handler_node)) {
        DBG_IPRINTF("hci_events_handler_register failed!!!\n");
    }
    DBG_IPRINTF("hci_test finished!!!\n");
}

#endif