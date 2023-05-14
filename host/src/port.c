#include <stdint.h>
#include <stddef.h>

#include "port.h"

static port_ui_t *s_port_ui = NULL;

uint8_t port_ui_register(port_ui_t *port_ui)
{
	if(port_ui){
		s_port_ui = port_ui;
		return 0;
	}
	return -1;
}

void port_transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb)
{
	if(s_port_ui->transport_send) {
		s_port_ui->transport_send(data, data_len, sent_cb);
	}
}

void port_transport_receive(uint8_t *data, uint16_t data_len, cb_fun_t received_cb)
{
	if(s_port_ui->transport_receive) {
		s_port_ui->transport_receive(data, data_len, received_cb);
	}
}

uint32_t port_handler_register(handler_t handler)
{
	if(s_port_ui->handler_register) {
		return s_port_ui->handler_register(handler);
	}
	return 0;
}

uint8_t port_handler_unregister(uint32_t handler_id)
{
	if(s_port_ui->handler_unregister) {
		return s_port_ui->handler_unregister(handler_id);
	}
	return -1;
}

uint8_t port_triggle_handler(uint32_t handler, void *param)
{
	if(s_port_ui->handler_unregister) {
		return s_port_ui->triggle_handler(handler, param);
	}
	return -1;
}

void port_debug_log(uint8_t *data, uint8_t data_len)
{
	if(s_port_ui->debug_log) {
		s_port_ui->debug_log(data, data_len);
	}
}

void port_hci_log(uint8_t *data, uint8_t data_len)
{
	if(s_port_ui->hci_log) {
		s_port_ui->hci_log(data, data_len);
	}
}

