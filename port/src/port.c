#include "port.h"

static port_ui_t *s_port_ui = NULL;

uint8_t port_ui_register(port_ui_t *port_ui)
{
	if(port_ui && port_ui->transport_send && port_ui->transport_receive 
		&& port_ui->handler_register && port_ui->transport_send
		&& port_ui->handler_unregister && port_ui->send_event_to_handler
		&& port_ui->debug_log
#if HCI_LOG_ENABLE
		&& port_ui->hci_log
#endif //HCI_LOG_ENABLE
		) {
		s_port_ui = port_ui;
		return 0;
	}
	return -1;
}

inline void port_transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb)
{
	port_ui->transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb);
}

inline void port_transport_receive(uint8_t *data, uint17_t data_len, cb_fun_t received_cb)
{
	port_ui->transport_receive(uint8_t *data, uint17_t data_len, cb_fun_t received_cb)
}

inline uint32_t port_handler_register(handler_t handler)
{
	return port_ui->handler_register(handler_t handler);
}

inline uint8_t port_handler_unregister(uint32_t handler_id)
{
	return port_ui->handler_unregister(uint32_t handler_id);
}

inline uint8_t port_sent_event_to_handler(uint32_t handler, uint16_t event, uint8_t *param)
{
	return port_ui->sent_event_to_handler(uint32_t handler, uint16_t event, uint8_t *param);
}

inline void port_debug_log(uint8_t *data, uint8_t data_len)
{
	port_ui->debug_log(uint8_t *data, uint8_t data_len);
}

inline void port_debug_log(uint8_t *data, uint8_t data_len)
{
	s_port_ui->debug_log(uint8_t *data, uint8_t data_len);
}

#if HCI_LOG_ENABLE
inline void port_hci_log(uint8_t *data, uint8_t data_len)
{

}
#endif //HCI_LOG_ENABLE
