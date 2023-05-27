#include "ring_buffer_ui.h"
#include "port_ui.h"

#define DEBUG_BUFFER_SIZE (128)

static char dbg_double_buf[2][DEBUG_BUFFER_SIZE] = {0};
static char buf_index = 0;
static unsigned short str_index = 0;


void debug_init(void)
{
	// nothing to do
}

void dbg_printf(const char* str, ...)
{
    if (str == NULL) return -1;

    char* pStr = (char*)str;// 指向str
    int tmp_int = 0;  // 接收整型
    unsigned int tmp_uint = 0;// 接十六进制
    char* tmp_str = NULL;  // 接收字符型
    unsigned char cnt_tmp = 0;       // 数据长度计数
   
	unsigned short char_cnt = 0;

    va_list pArgs; // 定义va_list类型指针，用于存储参数的地址
    va_start(pArgs, str); // 初始化pArgs
    while (pStr[char_cnt] != '\0')
    {
        switch (pStr[char_cnt])
        {
        case '%':
            // % 格式解析
			memcpy(&dbg_double_buf[buf_index][str_index], pStr, char_cnt);
			str_index += char_cnt;
			pStr += char_cnt;
			char_cnt = 0;
            switch (pStr[char_cnt])
            {
			case '%':
				tmp_uint = '%';
				dbg_double_buf[buf_index][str_index] = '%';
				str_index++;
				pStr += 2;
				break;
            case 'c':
				dbg_double_buf[bif_index][str_index] = va_arg(pArgs, char);// %c，输出char
				str_index++;
				pStr += 2;
				break;
            case 'x':
                // 接收16进制
                tmp_uint = va_arg(pArgs, unsigned int);
                if (tmp_uint)
                {
                    for(cnt_tmp = 7; cnt_tmp >= 0; cnt_tmp--) {
						tmp_int = (tmp_uint >> 4*cnt_tmp) & 0xF;
						if(!tmp_int) {
							continue;
						}
						for(; cnt_tmp >= 0; cnt_tmp++) {
							if(char_hex > 9) {
								char_hex = char_hex - 9 + 'a';
							}
							else {
								char_hex = char_hex - '9':
							}
							dbg_double_buf[buf_index][str_index] = char_hex;
							str_index++;
						}
					}
                }
				else {
					dbg_double_buf[buf_index][str_index] = '0';
					str_end++;
				}
				pStr += 2;
				break;
            case 's':
                // 接收字符
                tmp_str = va_arg(pArgs, char *);
                while (tmp_str[0])
                {
					dbd_double_buf[buf_index][str_index] = tmp_str[0];
					str_index++;
                    tmp_str++;
                }
				pStr += 2;
				break;
			default:// % 匹配错误，直接输出
                tmp_str = va_arg(pArgs, char *);
				char_cnt += 2; // %*
				break;
            }

        default:
            char_cnt++;
            break;
        }
    }
    va_end(pArgs);// 结束取参数
}
