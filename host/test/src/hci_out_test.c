#include <stdio.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "port_ui.h"
#include "debug_log.h"

static uint8_t receice_buf[64] = {0};
uint8_t data_tmp[4] = {0x01, 0x03, 0x0c, 0x00};

void hci_out_test_send(void *param);
void hci_out_test_receive(void *para);

void received_cb(void)
{
    DBG_IPRINTF("received:%x %x %x %x %x %x\n", 
        receice_buf[0], receice_buf[1], receice_buf[2], 
        receice_buf[3], receice_buf[4], receice_buf[5]);
    // port_add_timer(2000, hci_out_test_receive, NULL);
    port_transport_receive(receice_buf, 4, received_cb);
}

void sent_cb(void)
{
    DBG_IPRINTF("sent:%x %x %x %x\n", 
         data_tmp[0], data_tmp[1], data_tmp[2], data_tmp[3]);
    port_add_timer(2000, hci_out_test_send, NULL);
}

void hci_out_test_send(void *param)
{
    port_transport_send(data_tmp, sizeof(data_tmp), sent_cb);
}

void hci_out_test_receive(void *para)
{
    port_transport_receive(receice_buf, 4, received_cb);
}

void hci_out_test(void)
{
    port_add_timer(2000, hci_out_test_send, NULL);
    port_add_timer(1000, hci_out_test_receive, NULL);
}