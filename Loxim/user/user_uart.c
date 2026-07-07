#include "config.h"

UART_LOG_struct uart0_LogTCB;

#if UART0_EN==1
UART_DATA_struct uart0_DataTCB;

static void uart0_log_control(void)
{

	if(uart0_DataTCB.io_init == 0 
		|| uart0_DataTCB.tx_ok == 0
		|| lib_fre_loging())
	{
		return;
	}

   if(SysDelayU32Ms(&uart0_LogTCB.timer, 1000) == 1 
		&& uart0_LogTCB.allFlag == 1)  // 打印间隔没到
    {      
		lib_work_log();
#if I2C_DRIVE_EN==0
		MyPrintf("Gear=%d ", sysWorkTCB.gearMode);
#endif
		MyPrintf("\r\n");
    }
}


void USART1_IRQHandler(void)
{	
	if (LL_USART_IsActiveFlag_TXE(USART1) != RESET)
	{
		uint16_t txOut = uart0_DataTCB.txOut;
	
		if (uart0_DataTCB.txIn != uart0_DataTCB.txOut) 
		{ //优先发送按键协议数据   
			LL_USART_TransmitData8(USART1, uart0_DataTCB.txBuf[uart0_DataTCB.txOut++]);
			if(uart0_DataTCB.txOut >= UART0_TX_BUF_LEN)
				uart0_DataTCB.txOut = 0;
		} 
		else 
		{
			uart0_DataTCB.sending = 0;
			LL_USART_DisableIT_TXE(USART1);
		}
	}	
}

#endif // #if UART0_EN==1

void wait_tx_end(void)
{ 
#if UART0_EN==1
	uint32_t timerOut = GetSysDelayCnt();
    while(uart0_DataTCB.sending == 1)   // 等待发送完毕
	{
		if(GetSysDelayAbs(timerOut) > 1000)   // 若一秒还没发送完毕则强制退出
			break;
	}
#endif	
}

uint8_t app_is_txing(void)
{
#if UART0_EN==1	
	return uart0_DataTCB.sending;
#else
	return 0;
#endif	
}

uint8_t app_is_tx_enable(void)
{
#if UART0_EN==1	
	return (uart0_DataTCB.io_init && uart0_DataTCB.tx_ok);
#else
	return 0;
#endif	
}

// 启动打印
void app_start_printf(void)
{
#if UART0_EN==1	
    if(uart0_DataTCB.sending == 1 
		|| uart0_DataTCB.io_init == 0
		|| uart0_DataTCB.tx_ok == 0)
	{
        return;
	}
    
    uart0_DataTCB.sending = 1;

	LL_USART_EnableIT_TXE(USART1);  
#endif	
}

// 关闭串口
void disable_uart_tx(void)
{
#if UART0_EN==1	
	uart0_DataTCB.tx_ok = 0;
#endif	
}

// 打开串口
void ensable_uart_tx(void)
{
#if UART0_EN==1	
	uart0_DataTCB.tx_ok = 1;
#endif		
}

// 打印数据写入缓冲
void write_data_to_printf(char data)
{
#if UART0_EN==1	
    uart0_DataTCB.txBuf[uart0_DataTCB.txIn++] = data;
    
    if(uart0_DataTCB.txIn == UART0_TX_BUF_LEN)
        uart0_DataTCB.txIn = 0; 
#endif			
}

// mode:0上电第一次初始化 
void UART0_Init(uint8_t mode)
{	
#if UART0_EN==1	
	LL_USART_DeInit(USART1);
	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_USART1);
	LL_USART_InitTypeDef USART_InitStruct = {0};
	
	USART_InitStruct.BaudRate = UART_BAUDRATE;
	USART_InitStruct.DataWidth = LL_USART_DATAWIDTH_8B;
	USART_InitStruct.StopBits = LL_USART_STOPBITS_1;
	USART_InitStruct.Parity = LL_USART_PARITY_NONE;
	USART_InitStruct.TransferDirection = LL_USART_DIRECTION_TX_RX;
	USART_InitStruct.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
	USART_InitStruct.OverSampling = LL_USART_OVERSAMPLING_16;
	LL_USART_Init(USART1, &USART_InitStruct);
	
	LL_USART_ConfigAsyncMode(USART1);

	LL_USART_DisableIT_RXNE(USART1);	
	LL_USART_DisableIT_TXE(USART1);
	
	NVIC_SetPriority(USART1_IRQn,1);
    NVIC_EnableIRQ(USART1_IRQn);

	if(mode == 0)
	{
		mem_clr_u32((uint32_t*)&uart0_DataTCB, sizeof(uart0_DataTCB)/4);
		mem_clr_u32((uint32_t*)&uart0_LogTCB, sizeof(uart0_LogTCB)/4);
		uart0_LogTCB.allFlag = 1;   // 默认打开打印
	}
	else
	{
		LL_USART_SetBaudRate(USART1, SystemCoreClock
						  , LL_USART_OVERSAMPLING_16
						  , UART_BAUDRATE);		
		uart0_DataTCB.io_init = 1;
	}

	LL_USART_Enable(USART1);
	/******************打印开机数据****************/
	
	UART_TX_CFG();
	uart0_DataTCB.tx_ok = 1;
	if(mode == 0)
	{
		uart0_DataTCB.io_init = 1;	
		MyPrintf("power on\r\n"); 
		wait_tx_end();			
	}

	uart0_LogTCB.timer = GetSysDelayCnt();
#endif	
}

 
/*调试串口控制*/
void uart0_task(void)
{
#if UART0_EN
	if(lib_is_idle() == 0 && uart0_DataTCB.tx_ok == 1)
	{
		if(app_is_txing() == 0)
		{
			disable_uart_tx();
		}
	}
	else if(uart0_DataTCB.tx_ok == 0 && lib_is_idle())
	{
		LL_USART_SetBaudRate(USART1, SystemCoreClock
						  , LL_USART_OVERSAMPLING_16
						  , UART_BAUDRATE);		
		ensable_uart_tx();// 恢复串口，并更新串口波特率
	}
    uart0_log_control();               // log 打印处理
#endif	
}



