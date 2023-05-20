#include <stddef.h>

#include "port.h"

static port_ui_t *s_port_ui = NULL;

int port_ui_register(port_ui_t *port_ui)
{
	if(s_port_ui
		&& s_port_ui->transport_send
		&& s_port_ui->transport_receive
		&& s_port_ui->async_call_func
		&& s_port_ui->add_timer) {
		s_port_ui = port_ui;
		return 0;
	}
	return -1;
}

void port_transport_send(unsigned char *data, unsigned short data_len, cb_fun_t sent_cb)
{
	s_port_ui->transport_send(data, data_len, sent_cb);
}

void port_transport_receive(unsigned char *data, unsigned short data_len, cb_fun_t received_cb)
{
	s_port_ui->transport_receive(data, data_len, received_cb);
}

void port_async_call_func(void *func, void *param)
{
	s_port_ui->async_call_func(func, param);
}

void port_debug_log(unsigned char *data, unsigned short data_len)
{
	if(s_port_ui->debug_log) {
		s_port_ui->debug_log(data, data_len);
	}
}

void port_hci_log(unsigned char *data, unsigned short data_len)
{
	if(s_port_ui->hci_log) {
		s_port_ui->hci_log(data, data_len);
	}
}

