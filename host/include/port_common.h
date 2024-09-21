#ifndef _PORT_COMMON_H
#define _PORT_COMMON_H

typedef void (* cb_fun_t)(void *param);
typedef void (* async_func_t)(void **param);
typedef void (* timeout_cb_t)(void *param);

#endif //_PORT_COMMON_H