#ifndef _PORT_UI_H
#define _PORT_UI_H

#include "port_common.h"

void port_transport_send(unsigned char *data, unsigned short data_len, cb_fun_t sent_cb);
void port_transport_receive(unsigned char *data, unsigned short data_len, cb_fun_t received_cb);
void port_async_call_func(async_func_t func, void *param);
void port_add_timer(unsigned int timeout_ms, timeout_cb_t cb, void *param);
void port_debug_log(unsigned char *data, unsigned short data_len);
void port_hci_log(unsigned char *data, unsigned short data_len);

#endif //_PORT_UI_H