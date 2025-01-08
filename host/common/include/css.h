#ifndef _CSS_H
#define _CSS_H

// 1 data types definitions and formats
// 1.1 SERVICE UUID

// 1.2 LOCAL NAME
typedef uint8_t *shortened_local_name_format_t;
typedef uint8_t *complete_local_name_format_t;

// 1.3 FLAGS
#define FLAGS_LE_LIMITED_DISCOVERABLE_MODE  (0x01)
#define FLAGS_LE_GENERAL_DISCOVERABLE_MODE  (0x02)
#define FLAGS_BR_EDR_NOT_SUPPORTED  (0x04)
#define FLAGS_SIMULTANEOUS_LE_AND_BR_EDR  (0x08)
#define FLAGS_PREVIOUSLY_USED  (0x10)
typedef uint8_t flags_format_t;

#endif  // _CSS_H