#ifndef __USER_UART_H__
#define __USER_UART_H__

#include "config.h"
#include <stdio.h>

typedef struct {
    uint32_t allFlag:1;          // 1:打印工作状态
    uint32_t on_off:1;           // 串口模拟on_off开关动作
    uint32_t rev:30;

    uint32_t timer;
}UART_LOG_struct;

extern UART_LOG_struct uart0_LogTCB;

#define UART0_RX_BUF_LEN    128
#define UART0_TX_BUF_LEN    256

typedef struct {
    volatile uint32_t timer;
	uint32_t timerOut;
    
    volatile uint8_t rxLen;     				// 调试串口接收数据的长度
    volatile uint16_t txIn;
    volatile uint16_t txOut;
    volatile uint8_t sending:1;                	// 1:正在发送
    volatile uint8_t io_init:1;                	// 1:uart管脚已经初始化
	volatile uint8_t tx_ok:1; 	               	// 0:不能发送数据  1：可以发送数据
	volatile uint8_t rx_disable:1;				// 禁用串口
    volatile uint8_t state:3;        
	volatile uint8_t data_ready:1;  			// 新增：帧就绪标志
    uint8_t   rxBuf[UART0_RX_BUF_LEN];          // 存放调试串口接收的数据
    uint8_t   txBuf[UART0_TX_BUF_LEN];
}UART_DATA_struct;

void uart0_task(void);
void UART0_Init(uint8_t mode);
void write_data_to_printf(char data);
void app_start_printf(void);
void wait_tx_end(void);
void write_data_to_key_uart(uint8_t *buf, uint8_t len);
void app_disable_uart_tx(void);
void app_ensable_uart_tx(void);
#endif








