#ifndef _GATT_EVENTS_H
#define _GATT_EVENTS_H

typedef enum gatt_evt_id_u {
    GATT_EVT_OPENED,
} gatt_evt_id_t;

typedef union gatt_evt_param_u gatt_evt_param_t;

typedef void (*gatt_evt_handle_t)(gatt_evt_id_t evt_id, gatt_evt_param_t *evt_param, void *original_param);

typedef struct gatt_evt_handler_node_s {
    struct node_s *next;
    void *original_param;
    gatt_evt_handle_t handle;
} gatt_evt_handler_node_t;

// GATT_EVT_OPENED
typedef struct gatt_evt_opened_param_s {
    gap_handle_t gap_handle;
} gatt_evt_opened_param_t;

typedef union gatt_evt_param_u {
    gatt_evt_opened_param_t opened;
} gatt_evt_param_t;


#endif  // _GATT_EVENTS_H