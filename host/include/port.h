
#ifndef _PORT_H
#define _PORT_H

#include <stdint.h>

typedef void (* cb_fun_t)(uint16_t real_len);
typedef void (* async_func_t)(void *param);

typedef struct {
	void (*transport_send)(unsigned char *data, uint16_t data_len, cb_fun_t sent_cb);
	void (*transport_receive)(unsigned char *data, uint16_t data_len, cb_fun_t received_cb);
	unsigned char (*async_call_func)(async_func_t func, void *param);
	void (*debug_log)(unsigned char *data, unsigned char data_len);
	// void (*debug_log)(unsigned char* str, ...);
	void (*hci_log)(unsigned char *data, unsigned char data_len);
} port_ui_t;

unsigned char port_ui_register(port_ui_t *port_ui);

#endif //PORT_H
