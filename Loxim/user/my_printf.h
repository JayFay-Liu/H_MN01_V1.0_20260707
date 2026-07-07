#ifndef     __MY_PRINTF_H__
#define     __MY_PRINTF_H__


/*************     使用前需先配置下面接口**************************/
#include "config.h"

#define MyPrintfStartSend()       app_start_printf()//启动发送
#define MyPrintfWriteChar(ch)     write_data_to_printf(ch)// 将需要打印的字符写入串口缓冲区

/*****************************************************************************/




typedef uint8_t* my_va_list;
#define _MYINTSIZEOF(n)   ((sizeof(n) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define my_va_start(ap,v)   (ap = (my_va_list)&v + _MYINTSIZEOF(v))
#define my_va_arg(ap,t)      (*((t*)((ap += _MYINTSIZEOF(t)) - _MYINTSIZEOF(t))))
#define my_va_end(ap)       (ap = (my_va_list)0)




void MyPrintf(char *format,...);

static void PrintNull(void);
static void PrintCh(char data);
static void PrintInt(int dec);
static void PrintHex(uint32_t dec);
static void PrintStr(const char *ptr);


#endif
