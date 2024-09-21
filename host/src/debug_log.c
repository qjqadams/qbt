#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "port_ui.h"

#define DEBUG_OUTPUT_MODE (1)  //0: async output  1: sync output
#define DEBUG_BUFFER_SIZE (256)

static uint8_t dbg_double_buf[2][DEBUG_BUFFER_SIZE] = {0};
static uint8_t buf_index = 0;
static uint16_t str_index = 0;


// static void dbg_init(void)
// {
// 	// nothing to do
// }

static void dbg_async_func(void **params)
{
	port_debug_out(params[0], DEBUG_BUFFER_SIZE);
}

static inline void dbg_out(void *data, uint16_t data_len)
{
	uint16_t free_num = 0;

	// for(uint16_t tmp=0; tmp < data_len; tmp++) {
	// 	printf("%c-", *((uint8_t *)data + tmp));
	// }

	if(data_len) {
		free_num = (DEBUG_BUFFER_SIZE - 1) - str_index;
		if(data_len > free_num) {
			memcpy(&dbg_double_buf[buf_index][str_index], data, free_num);
			// output 
			port_async_call_func(dbg_async_func, 1, (void **)&dbg_double_buf[buf_index]);
			// switch buffer
			buf_index = !buf_index;
			str_index = 0;
			memcpy(&dbg_double_buf[buf_index][str_index], data + free_num, data_len - free_num);
			str_index += data_len - free_num;
		}
		else if(data_len == free_num) {
			// output
			memcpy(&dbg_double_buf[buf_index][str_index], data, data_len);
			port_async_call_func(dbg_async_func, 1, (void **)&dbg_double_buf[buf_index]);
			// switch buffer
			buf_index = !buf_index;
			str_index = 0;
		}
		else {
			memcpy(&dbg_double_buf[buf_index][str_index], data, data_len);
			str_index += data_len;
		}
	}
}

void dbg_printf(const char* str, ...)
{
    if (str == NULL) return;

    uint8_t *pStr = (uint8_t *)str;
    int32_t tmp_int = 0;
    uint32_t tmp_uint = 0;
    uint8_t *tmp_str = NULL;
    int16_t cnt_tmp = 0;
	uint16_t char_cnt = 0;

    va_list pArgs;
    va_start(pArgs, str);
    while (pStr[char_cnt] != '\0') {
        switch (pStr[char_cnt]) {
			case '%':
				// % 格式解析
				dbg_out(pStr, char_cnt);
				pStr += char_cnt;
				char_cnt = 0;
				switch (pStr[char_cnt + 1]) {
					case '%':
						tmp_uint = '%';
						dbg_out(&tmp_uint, 1);
						pStr += 2;
						break;
					case 'c':
						/* need a cast here since va_arg only takes fully promoted types */
						tmp_int = (uint8_t)va_arg(pArgs, int32_t);// %c，输出char
						dbg_out(&tmp_int, 1);
						pStr += 2;
						break;
					case 'x':
					case 'X':
						// 接收16进制
						tmp_uint = va_arg(pArgs, uint32_t);
						if (tmp_uint)
						{
							for(cnt_tmp = 7; cnt_tmp >= 0; cnt_tmp--) {
								tmp_int = (tmp_uint >> 4*cnt_tmp) & 0xF;
								if(!tmp_int) {
									continue;
								}
								for(; cnt_tmp >= 0; cnt_tmp--) {
									tmp_int = (tmp_uint >> 4*cnt_tmp) & 0xF;
									if(tmp_int > 9) {
										tmp_int = tmp_int - 10 + pStr[char_cnt + 1] - ('x' - 'a');
									}
									else {
										tmp_int = tmp_int + '0';
									}
									dbg_out(&tmp_int, 1);
								}
							}
						}
						else {
							tmp_int = '0';
							dbg_out(&tmp_int, 1);
						}
						pStr += 2;
						break;
					case 's':
						// 接收字符
						cnt_tmp = 0;
						tmp_str = va_arg(pArgs, uint8_t *);
						while (tmp_str[cnt_tmp]) {
							cnt_tmp++;
						}
						dbg_out(tmp_str, cnt_tmp++);
						pStr += 2;
						break;
					default:// % 匹配错误，直接输出
						tmp_str = va_arg(pArgs, uint8_t *);
						char_cnt += 2; // %*
						break;
				}
				break;
			default:
				char_cnt++;
				break;
        }
    }
	dbg_out(pStr, char_cnt);
	char_cnt++;
    va_end(pArgs);// 结束取参数

#if (DEBUG_OUTPUT_MODE == 0)
#elif (DEBUG_OUTPUT_MODE == 1)
		port_debug_out(dbg_double_buf[buf_index], str_index);
		str_index = 0;
#endif
}
