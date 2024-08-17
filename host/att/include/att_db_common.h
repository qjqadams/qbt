#ifndef _ATT_DB_COMMON_H
#define _ATT_DB_COMMON_H

#include <stdint.h>
#include "uuid_ui.h"

#define ATT_ATTRIBUTE_MAX_HANDLE  (256)
#define ATT_GROUP_TYPE_MAX_NUM  (8)

typedef enum att_access_type_u {
    ATT_ACCESS_TYPE_READ_VALUE,
    ATT_ACCESS_TYPE_READ_VALUE_INFO,
    ATT_ACCESS_TYPE_WRITE_VALUE,
} att_access_type_t;

typedef enum att_access_mode_u {
    ATT_ACCESS_MODE_BY_ADDR,
    ATT_ACCESS_MODE_DIRECTLY,
    ATT_ACCESS_MODE_BY_CB,
} att_access_mode_t;

typedef struct att_access_cb_read_value_param_s {
    uint16_t offset;
    uint16_t len;
    uint8_t *value;
} att_access_cb_read_value_param_t;

typedef struct att_access_cb_read_value_len_param_s {
    uint16_t *value_len;
    uint8_t **value_ptr;
} att_access_cb_read_value_info_param_t;

typedef struct att_access_cb_write_value_param_s {
    uint16_t offset;
    uint16_t len;
    uint8_t *value;
} att_access_cb_write_value_param_t;

typedef union att_access_cb_param_u {
    att_access_cb_read_value_param_t read_value;
    att_access_cb_read_value_info_param_t read_value_info;
    att_access_cb_write_value_param_t write_value;
} att_access_cb_param_t;

typedef uint8_t (*att_access_cb_t)(att_access_type_t type, att_access_cb_param_t *access_cb_param, void *original_param);

// Access attribute values by callbacks
typedef struct access_by_cb_s {
    att_access_cb_t cb;
    void *original_param;
} access_by_cb_t;

// Access attribute values directly
typedef struct access_directly_t {
    uint8_t len;
    uint8_t value[16];
} access_directly_t;

// Access attribute values by addr
typedef struct access_by_addr_s {
    uint8_t len;
    uint8_t *addr;
} access_by_addr_t;

typedef struct attribute_value_access_s {
    att_access_mode_t access_mode;
    union {
        access_by_cb_t by_cb;
        access_directly_t directly;
        access_by_addr_t by_addr;
    } u;
} __attribute__((packed)) attribute_value_access_t;

typedef struct att_attribute_s {
    uuid16_t type;
    uint8_t permissions;
    attribute_value_access_t access;
} __attribute__((packed)) att_attribute_t;

typedef struct att_db_info_u {
    att_attribute_t data_base[ATT_ATTRIBUTE_MAX_HANDLE + 1];
    uint16_t cur_max_handle;
    uuid16_t group_type[ATT_GROUP_TYPE_MAX_NUM];
    uint16_t group_type_num;
} att_db_info_t;

#endif  // _ATT_DB_COMMON_H