#include <stdio.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "port_ui.h"

#if 1  // 两个hci_cmd_send_req同时使用

typedef union gap_tmp_data_u {
    HCI_LE_Connection_Complete_t HCI_LE_Connection_Complete;
    HCI_LE_Enhanced_Connection_Complete_v1_t HCI_LE_Enhanced_Connection_Complete_v1;
    HCI_LE_Enhanced_Connection_Complete_v2_t HCI_LE_Enhanced_Connection_Complete_v2;
    HCI_LE_Meta_event_t HCI_LE_Meta_event;
} gap_tmp_data_t;

static hci_evt_handler_node_t hci_handler_node = {0};
static hci_cmd_send_node_t hci_cmd_send_node0 = {0}; 
static hci_cmd_send_node_t hci_cmd_send_node1 = {0};
static HCI_Set_Event_Mask_t HCI_Set_Event_Mask = {0};

static void hci_cmd_sent_cb(hci_event_packet_t *packet, void *original_param)
{
    if(packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
        if(packet->Event_Parameter.HCI_Command_Complete.Command_Opcode == HCI_READ_BD_ADDR_OPCODE) {
            static uint8_t cnt0 = 0;
            if(cnt0 < 10) {
                hci_cmd_send_node0.cb = hci_cmd_sent_cb;
                hci_cmd_send_node0.original_param = NULL;
                hci_cmd_send_node0.header.OpCode = HCI_READ_BD_ADDR_OPCODE;
                hci_cmd_send_node0.header.Parameter_Total_Length = sizeof(HCI_Read_BD_ADDR_t);
                hci_cmd_send_node0.Data0 = NULL;
                hci_cmd_send_node0.Data0_Len = 0;
                hci_cmd_send_node0.Data1 = NULL;
                hci_cmd_send_node0.Data1_Len = 0;
                hci_cmd_send_req(&hci_cmd_send_node0);
                DBG_IPRINTF("send HCI_READ_BD_ADDR_OPCODE cnt0=0x%x\n", cnt0);
            }
            cnt0++;
        }
        else if(packet->Event_Parameter.HCI_Command_Complete.Command_Opcode == HCI_SET_EVENT_MASK_OPCODE) {
            static uint8_t cnt1 = 0;
            if(cnt1 < 10) {
                hci_cmd_send_node1.cb = hci_cmd_sent_cb;
                hci_cmd_send_node1.original_param = NULL;
                hci_cmd_send_node1.header.OpCode = HCI_SET_EVENT_MASK_OPCODE;
                hci_cmd_send_node1.header.Parameter_Total_Length = sizeof(HCI_Set_Event_Mask_t);
                memset(HCI_Set_Event_Mask.Event_Mask, 0xFF, sizeof(HCI_Set_Event_Mask_t));
                hci_cmd_send_node1.Data0 = (uint8_t *)&HCI_Set_Event_Mask;
                hci_cmd_send_node1.Data0_Len = sizeof(HCI_Set_Event_Mask_t);
                hci_cmd_send_node1.Data1 = NULL;
                hci_cmd_send_node1.Data1_Len = 0;
                hci_cmd_send_req(&hci_cmd_send_node1);
                DBG_IPRINTF("send HCI_READ_BD_ADDR_OPCODE cnt1=0x%x\n", cnt1);
            }
            cnt1++;
        }
    }
}

static void hci_evt_handler(hci_evt_id_t evt_id, hci_evt_param_t *event_param, void *original_param)
{
    if(evt_id == HCI_EVT_OPENED) {
        DBG_IPRINTF("HCI_EVT_OPENED\n");
    }
    else if(evt_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        DBG_IPRINTF("HCI_EVT_EVENT_PACKET_RECEIVED\n");
    }
}

void hci_test(void)
{
    hci_init(TRANSPORT_H4);
    hci_handler_node.original_param = NULL;
    hci_handler_node.handle = hci_evt_handler;
    hci_evt_handler_register(&hci_handler_node);
    // read addr
    hci_cmd_send_node0.cb = hci_cmd_sent_cb;
    hci_cmd_send_node0.original_param = NULL;
    hci_cmd_send_node0.header.OpCode = HCI_READ_BD_ADDR_OPCODE;
    hci_cmd_send_node0.header.Parameter_Total_Length = sizeof(HCI_Read_BD_ADDR_t);
    hci_cmd_send_node0.Data0 = NULL;
    hci_cmd_send_node0.Data0_Len = 0;
    hci_cmd_send_node0.Data1 = NULL;
    hci_cmd_send_node0.Data1_Len = 0;
    hci_cmd_send_req(&hci_cmd_send_node0);
    hci_cmd_send_node1.cb = hci_cmd_sent_cb;
    hci_cmd_send_node1.original_param = NULL;
    hci_cmd_send_node1.header.OpCode = HCI_SET_EVENT_MASK_OPCODE;
    hci_cmd_send_node1.header.Parameter_Total_Length = sizeof(HCI_Set_Event_Mask_t);
    memset(HCI_Set_Event_Mask.Event_Mask, 0xFF, sizeof(HCI_Set_Event_Mask_t));
    hci_cmd_send_node1.Data0 = (uint8_t *)&HCI_Set_Event_Mask;
    hci_cmd_send_node1.Data0_Len = sizeof(HCI_Set_Event_Mask_t);
    hci_cmd_send_node1.Data1 = NULL;
    hci_cmd_send_node1.Data1_Len = 0;
    hci_cmd_send_req(&hci_cmd_send_node1);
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
    if(!hci_evt_handler_register(&hci_handler_node)) {
        DBG_IPRINTF("hci_evt_handler_register failed!!!\n");
    }
    DBG_IPRINTF("hci_test finished!!!\n");
}

#endif