#ifndef _PORT_UI_H
#define _PORT_UI_H

#include <stdint.h>
#include "port_common.h"

void port_transport_send(uint8_t *data, uint16_t data_len, cb_fun_t sent_cb, void *cb_param);
void port_transport_receive(uint8_t *data, uint16_t data_len, cb_fun_t received_cb, void *cb_param);
void port_async_call_func(async_func_t func, uint8_t param_num, void **params);
void port_add_timer(uint32_t timeout_ms, timeout_cb_t cb, void *param);
void port_debug_out(uint8_t *data, uint16_t data_len);
void port_btsnoop_out(uint8_t *data, uint16_t data_len);
uint64_t port_time_get(void);

#endif //_PORT_UI_H