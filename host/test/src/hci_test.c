#include <stdio.h>
#define DBG_INFO_ENABLE (1)
#include "debug_log.h"
#include "hci_ui.h"
#include "port_ui.h"

static hci_handler_node_t hci_handler_node = {0};
uint8_t hci_test_data_tmp[4] = {0x01, 0x03, 0x0c, 0x00};

void hci_test_cb(void *param);

static void hci_test_handle(uint8_t *packet)
{
    uint8_t *tmp = packet;

    DBG_IPRINTF("receive event: code=%x len=%x\n", tmp[0], tmp[1]);
}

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

void hci_test(void)
{
    hci_init(TRANSPORT_H4);
    hci_handler_node.handle = hci_test_handle;
    if(hci_event_handler_register(&hci_handler_node)) {
        DBG_IPRINTF("hci_event_handler_register failed!!!\n");
    }
    port_add_timer(2000, hci_test_cb, NULL);
    DBG_IPRINTF("hci_test finished!!!\n");
}