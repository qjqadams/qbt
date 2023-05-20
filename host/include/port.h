
#ifndef _PORT_H
#define _PORT_H

typedef void (* cb_fun_t)(unsigned short real_len);
typedef void (* async_func_t)(void *param);
typedef void (* timeout_cb_t)(void *param);

typedef struct {
	void (*transport_send)(unsigned char *data, unsigned short data_len, cb_fun_t sent_cb);
	void (*transport_receive)(unsigned char *data, unsigned short data_len, cb_fun_t received_cb);
	void (*async_call_func)(async_func_t func, void *param);
	void (*add_timer)(unsigned int timeout, timeout_cb_t cb, void *param);
	void (*debug_log)(unsigned char *data, unsigned short data_len);
	// void (*debug_log)(unsigned char* str, ...);
	void (*hci_log)(unsigned char *data, unsigned short data_len);
} port_ui_t;

int port_ui_register(port_ui_t *port_ui);

#endif //PORT_H
