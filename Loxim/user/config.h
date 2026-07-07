#ifndef __CONFIG__
#define __CONFIG__

#include "py32f002b_ll_rcc.h"
#include "py32f002b_ll_bus.h"
#include "py32f002b_ll_system.h"
#include "py32f002b_ll_exti.h"
#include "py32f002b_ll_cortex.h"
#include "py32f002b_ll_utils.h"
#include "py32f002b_ll_gpio.h"
#include "py32f002b_ll_adc.h"
#include "py32f002b_ll_tim.h"
#include "py32f002b_ll_pwr.h"
#include "py32f002b_ll_usart.h"
#include "py32f002b_ll_i2c.h"

#define  VP_CHANGE_EN			0	// 设为1则为软件设定和调VP，设为0则VP由硬件决定传给库里VP参数为0
#define	 I2C_DRIVE_EN			0	// 设为1则为I2C驱动，设为0则为GPIO口驱动

#include "lx8201_libs.h"
#include "user_gpio.h"
#include "user_work.h"
#include "user_adc.h"
#include "user_power.h"
#include "user_uart.h"
#include "my_printf.h"
#include "user_drive.h"

/***************驱动IO定义*****************/		
#if	I2C_DRIVE_EN==1		// 配置为I2C模式
#define		I2C_SCL_PORT		GPIOB
#define		I2C_SCL_PIN			LL_GPIO_PIN_3	
#define		I2C_SCL_PIN_CFG		{GPIO_SetMode(I2C_SCL_PORT, I2C_SCL_PIN, MY_GPIO_Mode_AF_OD);\
									GPIO_SetAFPin(I2C_SCL_PORT, I2C_SCL_PIN, LL_GPIO_AF_6);}

#define		I2C_SCL_INPUT_CFG	GPIO_SetMode(I2C_SCL_PORT, I2C_SCL_PIN, MY_GPIO_Mode_IPU)								
#define		I2C_SCL_PIN_DATA	GPIO_ReadPin(I2C_SCL_PORT, I2C_SCL_PIN)								
									
#define		I2C_SDA_PORT		GPIOB
#define		I2C_SDA_PIN			LL_GPIO_PIN_4	
#define		I2C_SDA_PIN_CFG		{GPIO_SetMode(I2C_SDA_PORT, I2C_SDA_PIN, MY_GPIO_Mode_AF_OD);\
									GPIO_SetAFPin(I2C_SDA_PORT, I2C_SDA_PIN, LL_GPIO_AF_6);}
									
#else					// 配置为IO口模式
#define		SLAVE1_ON			0		// 设1为高电平有效，0为低电平有效（按键接地）
#define		SLAVE1_PORT			GPIOB
#define		SLAVE1_PIN      	LL_GPIO_PIN_2
#if SLAVE1_ON==1
#define		SLAVE1_PIN_CFG  	GPIO_SetMode(SLAVE1_PORT,SLAVE1_PIN, MY_GPIO_Mode_IPD)
#elif SLAVE1_ON==0
#define		SLAVE1_PIN_CFG    	GPIO_SetMode(SLAVE1_PORT,SLAVE1_PIN, MY_GPIO_Mode_IPU)
#endif
#define		SLAVE1_DATA			GPIO_ReadPin(SLAVE1_PORT,SLAVE1_PIN)
						
#define		SLAVE2_ON			1		// 设1为高电平有效，0为低电平有效
#define		SLAVE2_PORT			GPIOB
#define		SLAVE2_PIN        	LL_GPIO_PIN_4
#if SLAVE2_ON==1
#define		SLAVE2_PIN_CFG    	GPIO_SetMode(SLAVE2_PORT,SLAVE2_PIN, MY_GPIO_Mode_IPD)
#elif SLAVE2_ON==0
#define		SLAVE2_PIN_CFG    	GPIO_SetMode(SLAVE2_PORT,SLAVE2_PIN, MY_GPIO_Mode_IPU)
#endif
#define		SLAVE2_DATA			GPIO_ReadPin(SLAVE2_PORT,SLAVE2_PIN)										
#endif

#define		UART0_EN            1 // 设为1打开串口调试功能，0则无串口调试功能

#define		SWDIO_CFG()    		{GPIO_SetMode(GPIOB,LL_GPIO_PIN_6,MY_GPIO_Mode_AF_PP);\
									GPIO_SetAFPin(GPIOB, LL_GPIO_PIN_6, LL_GPIO_AF_0);}
																			
#define		SWCLK_CFG()    		{GPIO_SetMode(GPIOA,LL_GPIO_PIN_2,MY_GPIO_Mode_AF_PP);\
									GPIO_SetAFPin(GPIOA, LL_GPIO_PIN_2, LL_GPIO_AF_0);}
	
#if  UART0_EN==1
#define		UART_TX_CFG()  		{GPIO_SetAFPin(GPIOB, LL_GPIO_PIN_6, LL_GPIO_AF_1);}
#else
#define		UART_TX_CFG()  										
#endif 

#define     UART_BAUDRATE       (19200) 	// 串口波特率

/***************工作参数设定********************/
#if I2C_DRIVE_EN==0							//IO模式下需要设定以下参数，I2C模式下由主机传参数
#define   	ATOMI_FRE           (1080)		// 中心频率，单位0.1kHZ，有效范围175-2500，追频范围+/-8%
#define		ATOMI_VOLT			(200)		// 设定电压VPinit，单位0.1V，有效范围30-260
#define		ATOMI_PWM_MIN		10			// 最小PWM，单位1%，有效范围10-50

#define		GEAR_SUM			2			// 档位数，1档工作30分钟后关机，2档工作6小时后关机
#define		GEAR1_MISTCUR		(400)		// 一档工作电流值，单位mA
#define		GEAR2_MISTCUR		(400)		// 二档工作电流值，单位mA

/***************工作时长设定********************/
#define		GEAR1_WORK_TIME		(30*60*1000)		// 一档工作时长：30分钟（单位ms）
#define		GEAR2_WORK_TIME		(6*60*60*1000)	// 二档工作时长：6小时（单位ms）
#endif
#define     FIND_FRE_PERIOD_S   (5)         // 追频间隔,单位S，设置0则工作过程中不追频

/***************驱动电流比例系数*****************/	
#define		ATOMI_CUE_K         27        	// ATOMI_CUE_K = (R3*10),根据硬件算，必须放大10倍

/***************flash写入参数定义 I2C模式必须要用************/	
#define		SAVE_DATA_FLASH		1			// 1: 写入数据到flash		0：禁用flash
#if SAVE_DATA_FLASH==1
#define		FLASH_RECORD_ADDR	(0x8005000)	// 写入数据基地址
#define		FLASH_RECORD_PAGENUM	3		// 记录页数,以作备份
#endif


/**************陶瓷片短路和开路检测参数定义*****************/	
#define		MIST_CUR_DEC_PERIOD			 	1		// 1ms 检测陶瓷片工作电流间隔时间
#define		SHORT_CUR_DEC_COUNT			 	1		// 短路连续检测次数，短路检测建议周期1mS，建议短路检测总时间最大为2mS，以免烧芯片	
#define		MIST_CUR_MAX				 	(2000)	// 单位0.1mA，建议设定值2000-4000
#define		MIST_OPENCUR_DETECT				0		// 1：启用陶瓷片开路检测		0:禁用陶瓷片开路检测
#if MIST_OPENCUR_DETECT==1
#define 	OPEN_CUR_DEC_COUNT       	 	20   	//开路连续检测次数，开路检测建议周期大一些，可以20mS，但是不建议大于防抖的时间。
#define		MIST_CUR_MIN				 	(50)	// 单位0.1mA，建议大于40，以免误报
#endif

#endif
