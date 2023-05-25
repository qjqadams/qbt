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

int Print(const char* str, ...)
{
    if (str == NULL) return -1;

	unsigned int ret_num = 0;// 返回打印字符的个数
    char* pStr = (char*)str;// 指向str
    int ArgIntVal = 0;  // 接收整型
    unsigned long ArgHexVal = 0;// 接十六进制
    char* ArgStrVal = NULL;  // 接收字符型
    double ArgFloVal = 0.0; // 接受浮点型
    unsigned long val_seg = 0;   // 数据切分
    unsigned long val_temp = 0;  // 临时保存数据
    int cnt = 0;       // 数据长度计数
    int i = 0;
   
	unsigned short char_cnt = 0;
	unsigned char *arg_uc = NULL;
	int *arg_int = NULL;
	unsigned int *arg_uint = NULL;

    va_list pArgs; // 定义va_list类型指针，用于存储参数的地址
    va_start(pArgs, str); // 初始化pArgs
    while (*pStr != '\0')
    {
        switch (*pStr)
        {
        case '%':
            // % 格式解析
            switch (*pStr)
            {
			case '%':
            	char_cnt++;
				memcpy(&dbg_double_buf[buf_index][str_index], pStr, char_cnt);	
				str_index += char_cnt;
				pStr += char_cnt + 1;
				char_cnt = 0;
				continue;
            case 'c':
                arg_uc = va_arg(pArgs, char);// %c，输出char
				memcpy(&dbg_double_buf[buf_index][str_index], pStr, char_cnt);	
				str_index += char_cnt;
                pStr += char_cnt + 2;
				char_cnt = 0;
				dbg_double_buf[bif_index] = (char)arg_val;
				str_index++;
				continue;
            case 'd':
                // 接收整型
                arg_int = va_arg(pArgs, int *);
                if (arg_int[0] < 0)// 如果为负数打印，负号
                {
                    arg_int[0] = -arg_int[0];// 取相反数
					memcpy(&dbg_double_buf[buf_index][str_index], pStr, char_cnt);	
					str_index += char_cnt;
					pStr += char_cnt + 2;
					dbg_double_buf[buf_index][str_index] = '-';
					str_index++;
                }
				
                char char_tmp[1] = {0};
                char_tmp[0] = () + '0';
				continue;
            case 'o':
                // 接收整型
                ArgIntVal = va_arg(pArgs, int);
                if (ArgIntVal < 0)// 如果为负数打印，负号
                {
                    ArgIntVal = -ArgIntVal;// 取相反数

                    my_send_char('-');
                    ret_num++;
                }
                val_seg = ArgIntVal;// 赋值给 val_seg处理数据
                // 计算ArgIntVal长度
                if (ArgIntVal)
                {
                    while (val_seg) {
                        cnt++;
                        val_seg /= 8;
                    }
                }
                else cnt = 1;// 数字0的长度为1

                ret_num += cnt;// 字符个数加上整数的长度

                // 将整数转为单个字符打印
                while (cnt)
                {
                    val_seg = ArgIntVal / m_pow_n(8, cnt - 1);
                    ArgIntVal %= m_pow_n(8, cnt - 1);
                    my_send_char((char)val_seg + '0');
                    cnt--;
                }
                pStr++;
				continue;
            case 'x':
                // 接收16进制
                ArgHexVal = va_arg(pArgs, unsigned long);
                val_seg = ArgHexVal;
                // 计算ArgIntVal长度
                if (ArgHexVal)
                {
                    while (val_seg) {
                        cnt++;
                        val_seg /= 16;
                    }
                }
                else cnt = 1;// 数字0的长度为1

                ret_num += cnt;// 字符个数加上整数的长度
                // 将整数转为单个字符打印
                while (cnt)
                {
                    val_seg = ArgHexVal / m_pow_n(16, cnt - 1);
                    ArgHexVal %= m_pow_n(16, cnt - 1);
                    if (val_seg <= 9)
                        my_send_char((char)val_seg + '0');
                    else
                    {
						//my_send_char((char)val_seg - 10 + 'a'); //小写字母
                        my_send_char((char)val_seg - 10 + 'A');
                    }
                    cnt--;
                }
                pStr++;
				continue;
            case 'b':
                // 接收整型
                ArgIntVal = va_arg(pArgs, int);
                val_seg = ArgIntVal;
                // 计算ArgIntVal长度
                if (ArgIntVal)
                {
                    while (val_seg) {
                        cnt++;
                        val_seg /= 2;
                    }
                }
                else cnt = 1;// 数字0的长度为1

                ret_num += cnt;// 字符个数加上整数的长度
                // 将整数转为单个字符打印
                while (cnt)
                {
                    val_seg = ArgIntVal / m_pow_n(2, cnt - 1);
                    ArgIntVal %= m_pow_n(2, cnt - 1);
                    my_send_char((char)val_seg + '0');
                    cnt--;
                }
                pStr++;
				continue;
            case 's':
                // 接收字符
                ArgStrVal = va_arg(pArgs, char*);
                ret_num += (unsigned int)strlen(ArgStrVal);
                while (*ArgStrVal)
                {
                    my_send_char(*ArgStrVal);
                    ArgStrVal++;
                }

                pStr++;
				continue;

			default:// % 匹配错误，暂输出空格
				char_cnt += 2; // %*
				continue;
            }


        default:
            char_cnt++;
            break;
        }
        pStr++;
    }
    va_end(pArgs);// 结束取参数

    return ret_num;
}
