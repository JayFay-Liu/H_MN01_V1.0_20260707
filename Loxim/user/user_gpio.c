#include "config.h"


void GPIO_SetMode(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint32_t GPIO_Mode) 
{ 
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
  
	GPIO_InitStruct.Pin = GPIO_Pin;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	
	if(MY_GPIO_Mode_Out_PP == GPIO_Mode)
	{
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;     
	}
	else if(MY_GPIO_Mode_Out_OD == GPIO_Mode)
	{
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;  
	}
	else if(MY_GPIO_Mode_IPU == GPIO_Mode) 
	{
		GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
		GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	}
	else if(MY_GPIO_Mode_IPD == GPIO_Mode)
	{
		GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
		GPIO_InitStruct.Pull = LL_GPIO_PULL_DOWN;
	}
	else if(MY_GPIO_Mode_FLOATING == GPIO_Mode)
	{
		GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
	}
	else if(MY_GPIO_Mode_AF_OD == GPIO_Mode)
	{
		GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;  
		GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	}
	else if(MY_GPIO_Mode_AF_PP == GPIO_Mode)
	{
		GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
		GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;  
	}
	else if(MY_GPIO_Mode_AIN == GPIO_Mode)
	{
		GPIO_InitStruct.Mode = LL_GPIO_MODE_ANALOG;
	}
              
 
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH; 

	LL_GPIO_Init(GPIOx, &GPIO_InitStruct);              
} 

uint32_t GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint32_t PinMask)
{
	return LL_GPIO_IsInputPinSet(GPIOx, PinMask);
}

void GPIO_SetAFPin(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Alternate)
{
	if(Pin < LL_GPIO_PIN_8)
	{
		LL_GPIO_SetAFPin_0_7(GPIOx, Pin, Alternate);
	}
	else
	{
		LL_GPIO_SetAFPin_8_15(GPIOx, Pin, Alternate);
	}
}

void mem_clr_u32(uint32_t* str, uint32_t len)
{
	while(len--)
	{
		*str++ = 0;
	}
}

void mem_clr_u8(uint8_t* str, uint32_t len)
{
	while(len--)
	{
		*str++ = 0;
	}
}

/*Function for GPIO Mode to Set*/
static void gpio_init(void)
{
	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOC);
	
	SWDIO_CFG();
	SWCLK_CFG();
	
	LED_Init();
}	

/***************LED控制函数实现*****************/
void LED_Init(void)
{
	// LED1 (PB0) 初始化，低电平亮
	GPIO_SetMode(LED1_PORT, LED1_PIN, MY_GPIO_Mode_Out_PP);
	LED1_Off();  // 默认熄灭
	
	// LED2 (PA0) 初始化，低电平亮
	GPIO_SetMode(LED2_PORT, LED2_PIN, MY_GPIO_Mode_Out_PP);
	LED2_Off();  // 默认熄灭

}

void LED1_On(void)
{
	LL_GPIO_SetOutputPin(LED1_PORT, LED1_PIN);  // 高电平亮
}

void LED1_Off(void)
{
	LL_GPIO_ResetOutputPin(LED1_PORT, LED1_PIN);   // 低电平灭
}

void LED2_On(void)
{
	LL_GPIO_SetOutputPin(LED2_PORT, LED2_PIN);  // 高电平亮
}

void LED2_Off(void)
{
	LL_GPIO_ResetOutputPin(LED2_PORT, LED2_PIN);   // 低电平灭
}

// void LED3_On(void)
// {
// 	LL_GPIO_ResetOutputPin(LED3_PORT, LED3_PIN);  // 低电平亮
// }

// void LED3_Off(void)
// {
// 	LL_GPIO_SetOutputPin(LED3_PORT, LED3_PIN);   // 高电平灭
// }

void LED_Update(uint8_t gearMode)
{
	if(gearMode == 0)
	{
		// 待机或关机，两灯都灭
		LED1_Off();
		LED2_Off();
	}
	else if(gearMode == 1)
	{
		// 1档：雾化低档，LED1亮
		LED1_On();
		LED2_Off();
	}
	else if(gearMode == 2)
	{
		// 2档：雾化高档，LED2亮
		LED1_Off();
		LED2_On();
	}
}

/*Function for System Entry to Power Down Mode */
void PowerDownFunction(void)
{
	LL_ADC_Reset(ADC1);
#if I2C_DRIVE_EN==1	
	LL_I2C_DeInit(I2C1);
#endif	
	LL_USART_DeInit(USART1);
	LL_TIM_DeInit(TIM1);	

	GPIO_SetMode(GPIOA,LL_GPIO_PIN_ALL & (~LED2_PIN),MY_GPIO_Mode_IPD);  // 保留LED2引脚
	GPIO_SetMode(GPIOB,LL_GPIO_PIN_ALL & (~LED1_PIN) & (~LL_GPIO_PIN_2) & (~LED3_PIN),MY_GPIO_Mode_IPD);  // 保留LED1和PB2
	GPIO_SetMode(GPIOC,LL_GPIO_PIN_ALL & (~LL_GPIO_PIN_1),MY_GPIO_Mode_IPD);
	
	GPIO_SetMode(GPIOC,LL_GPIO_PIN_1,MY_GPIO_Mode_Out_PP);
	GPIOC->BRR = LL_GPIO_PIN_1;
	
	GPIO_SetMode(GPIOA,LL_GPIO_PIN_6,MY_GPIO_Mode_AIN);
#if VP_CHANGE_EN==1
	GPIO_SetMode(GPIOB,LL_GPIO_PIN_1,MY_GPIO_Mode_AIN);
#endif
	
	// 熄灭所有LED
	LED1_Off();
	LED2_Off();
	
	LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSISYS);
	while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSISYS){}

#if I2C_DRIVE_EN==1	
	GPIO_SetMode(GPIOB,LL_GPIO_PIN_3,MY_GPIO_Mode_IPU);
	LL_EXTI_InitTypeDef EXTI_InitStruct = {0};
	EXTI_InitStruct.LineCommand = ENABLE;
	EXTI_InitStruct.Mode = LL_EXTI_MODE_EVENT;
	EXTI_InitStruct.Trigger = LL_EXTI_TRIGGER_FALLING;
	EXTI_InitStruct.Line = LL_EXTI_LINE_3;
	LL_EXTI_Init(&EXTI_InitStruct);
	LL_EXTI_SetEXTISource(LL_EXTI_CONFIG_PORTB,LL_EXTI_CONFIG_LINE3);
#else 
	// PB2 按键中断唤醒（低电平触发，因为按键按下接地）
	SLAVE1_PIN_CFG;
	LL_EXTI_InitTypeDef EXTI_InitStruct = {0};
	EXTI_InitStruct.LineCommand = ENABLE;
	EXTI_InitStruct.Mode = LL_EXTI_MODE_EVENT;
	
	#if SLAVE1_ON == 1
	EXTI_InitStruct.Trigger = LL_EXTI_TRIGGER_RISING;  // 高电平触发
	#elif SLAVE1_ON == 0
	EXTI_InitStruct.Trigger = LL_EXTI_TRIGGER_FALLING; // 低电平触发
	#endif
	
	EXTI_InitStruct.Line = LL_EXTI_LINE_2;  // PB2对应EXTI_LINE_2
	LL_EXTI_Init(&EXTI_InitStruct);
	LL_EXTI_SetEXTISource(LL_EXTI_CONFIG_PORTB,LL_EXTI_CONFIG_LINE2);

	NVIC_SetPriority(EXTI2_3_IRQn,1);
	NVIC_EnableIRQ(EXTI2_3_IRQn);	
#endif
	
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
	LL_PWR_SetLprMode(LL_PWR_LPR_MODE_LPR);
	LL_PWR_SetStopModeSramVoltCtrl(LL_PWR_SRAM_RETENTION_VOLT_CTRL_LDO);
	
	NVIC_DisableIRQ(SysTick_IRQn);
	LL_LPM_EnableDeepSleep();
	
/*****************进入休眠前，如外部唤醒，则退出***************/
#if I2C_DRIVE_EN==1
	if(I2C_SCL_PIN_DATA == 0)	
	{
		NVIC_EnableIRQ(SysTick_IRQn);	
		return ;
	}
#else
	if(SLAVE1_DATA == (1-SLAVE1_ON))  // 按键按下时唤醒
	{
		NVIC_EnableIRQ(SysTick_IRQn);	
		return ;
	}
#endif	
	
	__WFI();
	LL_LPM_EnableSleep();
	NVIC_EnableIRQ(SysTick_IRQn);	
}

void EXTI2_3_IRQHandler(void)
{
	if(LL_EXTI_ReadFlag(LL_EXTI_LINE_2)&LL_EXTI_LINE_2)
	{
		LL_EXTI_ClearFlag(LL_EXTI_LINE_2);
	}
	if(LL_EXTI_ReadFlag(LL_EXTI_LINE_3)&LL_EXTI_LINE_3)
	{
		LL_EXTI_ClearFlag(LL_EXTI_LINE_3);
	}	
}

void EXTI4_15_IRQHandler(void)
{
	if(LL_EXTI_ReadFlag(LL_EXTI_LINE_4)&LL_EXTI_LINE_4)
	{
		LL_EXTI_ClearFlag(LL_EXTI_LINE_4);
	}		
}


/*Function for all task to Init*/
void init_all_task(void)
{
	work_init();
	lib_init(&sysWorkTCB.setParaTCB,0);
	gpio_init();
	UART0_Init(0);
	Drive_init();
	adc_init();
	power_init();
	LED_Update(sysWorkTCB.gearMode);  // 初始化时更新LED状态
}
