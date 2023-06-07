#ifndef _DEBUG_LOG_H
#define _DEBUG_LOG_H

#include <stdint.h>

#define DBG_LEVEL_NULL  (0)
#define DBG_LEVEL_ASSERT  (1)
#define DBG_LEVEL_ERROR  (2)
#define DBG_LEVEL_WARNING  (3)
#define DBG_LEVEL_INFO  (4)

#if DBG_INFO_ENABLE
#define DBG_LEVEL DBG_LEVEL_INFO
#elif DBG_WARNING_ENABLE
#define DBG_LEVEL DBG_LEVEL_WARNING
#elif DBG_ERROR_ENABLE
#define DBG_LEVEL DBG_LEVEL_ERROR
#elif DBG_ASSERT_ENABLE
#define DBG_LEVEL DBG_LEVEL_ASSERT
#else
#define DBG_LEVEL DBG_LEVEL_NULL
#endif

#if (DBG_LEVEL_ERROR <= DBG_LEVEL)
#define DBG_EPRINTF(format, ...) dbg_printf(format,  ## __VA_ARGS__)
#else
#define DBG_EPRINTF(...)
#endif

#if (DBG_LEVEL_WARNING <= DBG_LEVEL)
#define DBG_WPRINTF(format, ...) dbg_printf(format,  ## __VA_ARGS__)
#else
#define DBG_WPRINTF(...)
#endif

#if (DBG_LEVEL_INFO <= DBG_LEVEL)
#define DBG_IPRINTF(format, ...) dbg_printf(format,  ## __VA_ARGS__)
#else
#define DBG_IPRINTF(...)
#endif

#if (DBG_LEVEL_ASSERT <= DBG_LEVEL)
#define DBG_ASSERT(condition)         if (condition) {} else { dbg_printf("assert: %s %x", __FILE__, __LINE__); }
#endif

void dbg_printf(const char* str, ...);

#endif //_DEBUG_LOG_H