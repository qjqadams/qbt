#include <stdio.h>
#define DBG_INFO_ENABLE (1)
#include "port_ui.h"
#include "debug_log.h"

static char receice_buf[64] = {0};
char data_tmp[4] = {0x01, 0x03, 0x0c, 0x00};

void hci_out_test_cb(void *param);

void received_cb(unsigned short real_len)
{
    DBG_IPRINTF("receive:%x %x %x %x %x %x\n", 
        receice_buf[0], receice_buf[1], receice_buf[2], 
        receice_buf[3], receice_buf[4], receice_buf[5]);
    port_add_timer(2000, hci_out_test_cb, NULL);
}

void sent_cb(unsigned short real_len)
{
    port_transport_receive(receice_buf, 7, received_cb);
}

void hci_out_test_cb(void *param)
{
    DBG_IPRINTF("send:%x %x %x %x\n", 
         data_tmp[0], data_tmp[1], data_tmp[2], data_tmp[3]);
        port_transport_send(data_tmp, sizeof(data_tmp), sent_cb);
}

void hci_out_test(void)
{
    port_add_timer(2000, hci_out_test_cb, NULL);
}