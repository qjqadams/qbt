
#ifndef _PORT_H
#define _PORT_H

#include <stdint.h>
#include "port_common.h"

typedef struct {
	void (*transport_send)(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb, void *cb_param);
	void (*transport_receive)(uint8_t *data, uint16_t data_len, cb_fun_t received_cb, void *cb_param);
	void (*async_call_func)(async_func_t func, uint8_t param_num, void **params);
	void (*add_timer)(uint32_t timeout_ms, timeout_cb_t cb, void *param); //ms
	void (*debug_out)(uint8_t *data, uint16_t data_len);
	// void (*debug_out)(uint8_t* str, ...);
	void (*btsnoop_out)(uint8_t *data, uint16_t data_len);
	uint64_t (*time_get)(void);
} port_ui_t;

uint8_t port_ui_register(port_ui_t *port_ui);

#endif //PORT_H
