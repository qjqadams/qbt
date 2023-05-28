#include <stdio.h>
#include "port_ui.h"

static char receice_buf[64] = {0};

void received_cb(unsigned short real_len)
{
    printf("receive complete!!! %d\n", real_len);
    for(unsigned char cnt = 0; cnt < real_len; cnt++) {
        printf("[%d] %x\n", cnt, (unsigned int)receice_buf[cnt]);
    }
}

void sent_cb(unsigned short real_len)
{
    printf("send complete!!! %d\n", real_len);
    port_transport_receive(receice_buf, 4, received_cb);
}

void hci_out_test_cb(void *param)
{
    char data[4] = {0x01, 0x03, 0x0c, 0x00};
    port_transport_send(data, sizeof(data), sent_cb);
}

void hci_out_test(void)
{
    port_add_timer(2000, hci_out_test_cb, NULL);
}