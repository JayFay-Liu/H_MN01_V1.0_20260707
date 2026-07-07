/*****************************************************************
File Name: my_printf.c
Author: 
Date: 
Version: 
Function: 
Modify record:
*****************************************************************/

#include "config.h"

extern UART_LOG_struct uart0_LogTCB;

uint8_t dataLen = 0;
my_va_list ap;
char dataFill;

void MyPrintf(char *format,...)  
{     
	my_va_list ap;      
	my_va_start(ap,format);     //将ap指向第一个实际参数的地址  

	if(uart0_LogTCB.allFlag == 0)
		return;
	
	dataLen = 0;
	while(*format)      
	{          
		if(*format != '%')          
		{              
			MyPrintfWriteChar(*format);              
			format++;          
		}          
		else          
		{             
			format++;    
            
            if((*format) >= '0' && (*format)<='9')
            {
                dataLen = (uint8_t)((*format)-'0');
                format++; 
				if(0 == dataLen)
					dataFill = '0';
				else
					dataFill = ' ';
				
				if((*format) >= '0' && (*format)<='9')
				{
					dataLen = (uint8_t)((*format)-'0');
					format++; 
				}				
            }
                    
			switch(*format)              
			{                  
				case 'c': 
				case 'C':
				{                      
					char my_valch = my_va_arg(ap,int);  //记录当前实践参数所在地址                    
					MyPrintfWriteChar(my_valch);                      
					format++;                      
					break;                  
				}   
				case 'D':
				case 'd':                  
				{                      
					int my_valint = my_va_arg(ap,int);  
				    if(my_valint == 0)      
				    {
						if(dataLen>0)
						{
							dataLen--;
							PrintNull();
						}
						MyPrintfWriteChar((char)('0'));  
				    }
					else
						PrintInt(my_valint);    
					
					format++;                     
					break;                  
				}  
				case 'X':
				case 'x':                  
				{                      
					int my_valint = my_va_arg(ap,int);    
				    if(my_valint == 0)      
				    {
						if(dataLen>0)
						{
							dataLen--;
							PrintNull();
						}
						MyPrintfWriteChar((char)('0'));  
				    }
					else
						PrintHex(my_valint);    
					
					format++;                     
					break;                  
				}
				case 'S':
				case 's':                  
				{                      
					char *my_valstr = my_va_arg(ap,char *);                      
					PrintStr(my_valstr);                      
					format++;                      
					break;                  
				}                  
				default:                  
				{                      
					MyPrintfWriteChar(*format);                      
					format++;                  
				}              
			}            
		}      
	}    
	my_va_end(ap);     
	MyPrintfStartSend();
}



static void PrintNull(void)
{
	while(dataLen)
	{
		MyPrintfWriteChar((char)(dataFill));  
		dataLen--;
	}
}

static void PrintInt(int dec)     //输出整型数
{      
    
    if(dec == 0)      
    {
        PrintNull();
        return;
    }      
    else if(dec <0)
    {
        dec = 0 - dec;
        MyPrintfWriteChar((char)('-'));
    }

    if(dataLen > 0)
        dataLen--;
    
    PrintInt(dec / 10);      
    MyPrintfWriteChar((char)(dec % 10 + '0'));  
}    


static void PrintHex(uint32_t dec)     //输出整型数
{      
    if(dec == 0)      
    {    
        PrintNull();

        return;
    }      

    if(dataLen > 0)
        dataLen--;

    PrintHex(dec>>4);  
    dec -=((dec>>4)<<4);
    
    if(dec<10)
        MyPrintfWriteChar((char)(dec + '0'));  
    else
        MyPrintfWriteChar((char)(dec  + 55)); 
} 



static void PrintStr(const char *ptr)        //输出字符串
{      
	while(*ptr)      
	{          
		MyPrintfWriteChar(*ptr);          
		ptr++;      
	}  
}    

