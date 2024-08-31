#ifndef _GATT_INTERNAL_H_
#define _GATT_INTERNAL_H_

#include "assigned_numbers.h"
#include "att_ui.h"
#include "gatt_common.h"

#define GATT_SERVER_MAX_NUM  (4)
#define GATT_CLIENT_MAX_NUM  (4)

typedef struct gatt_context_s {
    gatt_server_context_t *server_contexts[GATT_SERVER_MAX_NUM];
} gatt_context_t;

extern gatt_context_t gatt_context;

#endif  // _GATT_INTERNAL_H_