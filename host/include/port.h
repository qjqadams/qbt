
#ifndef _PORT_H
#define _PORT_H

#include <stdint.h>

typedef void (* cb_fun_t)(uint16_t real_len);
typedef void (* handler_t)(void *param);

typedef struct {
	void (*transport_send)(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb);
	void (*transport_receive)(uint8_t *data, uint16_t data_len, cb_fun_t received_cb);
	uint32_t (*handler_register)(handler_t handler);
	uint8_t (*handler_unregister)(uint32_t handler_id);
	uint8_t (*triggle_handler)(uint32_t handler_id, void *param);
	void (*debug_log)(uint8_t *data, uint8_t data_len);
	// void (*debug_log)(uint8_t* str, ...);
	void (*hci_log)(uint8_t *data, uint8_t data_len);
} port_ui_t;

uint8_t port_ui_register(port_ui_t *port_ui);

#endif //PORT_H
