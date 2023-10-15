#ifndef _DEBUG_LOG_H
#define _DEBUG_LOG_H

#define DBG_LEVEL_NULL  (0)
#define DBG_LEVEL_ASSERT  (1)
#define DBG_LEVEL_ERROR  (2)
#define DBG_LEVEL_WARNING  (3)
#define DBG_LEVEL_INFO  (4)

#ifndef DBG_LEVEL
#define DBG_LEVEL  (DBG_LEVEL_ASSERT)
#endif 

#if (DBG_LEVEL_ASSERT <= DBG_LEVEL)
#define DBG_ASSERT(condition)         if (condition) {} else { dbg_printf("[ASSERT %s 0x%x] ", __FILE__, __LINE__); while(1);}
#else
#define DBG_ASSERT(...)
#endif

#if (DBG_LEVEL_ERROR <= DBG_LEVEL)
#define DBG_EPRINTF(format, ...) dbg_printf("[ERROR %s 0x%x] "format, __FILE__, __LINE__, ## __VA_ARGS__)
#else
#define DBG_EPRINTF(...)
#endif

#if (DBG_LEVEL_WARNING <= DBG_LEVEL)
#define DBG_WPRINTF(format, ...) dbg_printf("[WARNNING %s 0x%x] "format, __FILE__, __LINE__, ## __VA_ARGS__)
#else
#define DBG_WPRINTF(...)
#endif

#if (DBG_LEVEL_INFO <= DBG_LEVEL)
#define DBG_IPRINTF(format, ...) dbg_printf("[INFO %s 0x%x] "format, __FILE__, __LINE__, ## __VA_ARGS__)
#else
#define DBG_IPRINTF(...)
#endif

void dbg_printf(const char* str, ...);

#endif //_DEBUG_LOG_H