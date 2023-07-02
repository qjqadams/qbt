#include <stdio.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "hci_ui.h"
#include "port_ui.h"

static hci_handler_node_t hci_handler_node = {0};
uint8_t hci_test_data_tmp[4] = {0x01, 0x03, 0x0c, 0x00};

void hci_test_cb(void *param);

static void hci_test_handle(uint16_t event_id, void *param)
{
    if(event_id == HCI_EVT_EVENT_PACKET_RECEIVED) {
        hci_evt_event_packet_received_param_t *event_packet = param;
        HCI_Command_Complete_t *HCI_Command_Complete = NULL;

        if(event_packet->header.Event_Code == HCI_COMMAND_COMPLETE_EVENT_CODE) {
            HCI_Command_Complete = &event_packet->Event_Parameter.HCI_Command_Complete;
            DBG_IPRINTF("receive event: Num_HCI_Command_Packets=%x Command_Opcode=%x\n", 
                HCI_Command_Complete->Num_HCI_Command_Packets, HCI_Command_Complete->Command_Opcode);
        }
    }
}

#if 0
static void hci_test_sent_cb(void)
{
    port_add_timer(2000, hci_test_cb, NULL);
}

void hci_test_cb(void *param)
{
    DBG_IPRINTF("send:%x %x %x %x\n", 
         hci_test_data_tmp[0], hci_test_data_tmp[1], hci_test_data_tmp[2], hci_test_data_tmp[3]);
        port_transport_send(hci_test_data_tmp, sizeof(hci_test_data_tmp), hci_test_sent_cb);
}
#endif
void hci_test(void)
{
    hci_init(TRANSPORT_H4);
    hci_handler_node.handle = hci_test_handle;
    hci_handler_node.event_id = HCI_EVT_EVENT_PACKET_RECEIVED;
    if(hci_events_handler_register(&hci_handler_node)) {
        DBG_IPRINTF("hci_events_handler_register failed!!!\n");
    }
    DBG_IPRINTF("hci_test finished!!!\n");
}