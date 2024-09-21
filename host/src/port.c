#include <stddef.h>

#include "port.h"

static port_ui_t *s_port_ui = NULL;

uint8_t port_ui_register(port_ui_t *port_ui)
{
	if(port_ui
		&& port_ui->transport_send
		&& port_ui->transport_receive
		&& port_ui->async_call_func
		&& port_ui->add_timer
		&& port_ui->debug_out
		&& port_ui->btsnoop_out) {
		s_port_ui = port_ui;
		return 0;
	}
	return 1;
}

void port_transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb, void *cb_param)
{
	s_port_ui->transport_send(data, data_len, sent_cb, cb_param);
}

void port_transport_receive(uint8_t *data, uint16_t data_len, cb_fun_t received_cb, void *cb_param)
{
	s_port_ui->transport_receive(data, data_len, received_cb, cb_param);
}

void port_async_call_func(async_func_t func, uint8_t param_num, void **params)
{
	s_port_ui->async_call_func(func, param_num, params);
}

void port_add_timer(uint32_t timeout_ms, timeout_cb_t cb, void *param)
{
	s_port_ui->add_timer(timeout_ms, cb, param);
}

void port_debug_out(uint8_t *data, uint16_t data_len)
{
	s_port_ui->debug_out(data, data_len);
}

void port_btsnoop_out(uint8_t *data, uint16_t data_len)
{
	s_port_ui->btsnoop_out(data, data_len);
}

uint64_t port_time_get(void)
{
	return s_port_ui->time_get();
}
