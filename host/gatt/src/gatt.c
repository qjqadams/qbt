#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "gatt_internal.h"

// Client Supported Features bit assignments
#define CLIENT_SUPPORTED_FEATURES_ROBUST_CACHING  (0x01)
#define CLIENT_SUPPORTED_FEATURES_ENHANCED_ATT_BEARER  (0x02)
#define CLIENT_SUPPORTED_FEATURES_MULTIPLE_HANDLE_VALUE_NOTIFICATIONS  (0x04)
// Client Supported Features bit mask
#define CLIENT_SUPPORTED_FEATURES_ROBUST_CACHING_MASK  (0x01)
#define CLIENT_SUPPORTED_FEATURES_ENHANCED_ATT_BEARER_MASK  (0x02)
#define CLIENT_SUPPORTED_FEATURES_MULTIPLE_HANDLE_VALUE_NOTIFICATIONS_MASK  (0x04)

// Server Supported Features bit assignments
#define SERVER_SUPPORTED_FEATURES_EATT_SUPPORTED  (0x01)
// Server Supported Features bit mask
#define SERVER_SUPPORTED_FEATURES_EATT_SUPPORTED_MASK  (0x01)

gatt_context_t gatt_context = {0};

void gatt_init(void)
{
    DBG_IPRINTF("gatt_init start\n");
}