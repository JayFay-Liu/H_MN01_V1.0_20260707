#ifndef __LX8201_LIBS_H__
#define __LX8201_LIBS_H__

#include "py32f0xx_hal.h"

typedef struct{
	uint8_t  pwm;    	// 设置最小PWM/获取当前PWM 	1%，设置的有效区间10-50
	uint8_t  frePeriod; // 设置追频周期				S，建议设置为1-10，如果工作中不追频设为0
	uint16_t vol;    	// 设置启动电压/获取工作电压	0.1V，设置的有效区间30-260，如果工作电压由硬件参数设置则设为0
	uint16_t cur;    	// 设置/获取工作电流     	0.1mA，设置的有效区间1-999
	uint16_t fre;    	// 设置中心频率/获取工作频率  0.1kHz，设置的有效区间175-2500。将最高位置1，则库里会打印追频细节数据
}WORK_PARA_struct;

/*********************************************************
 上电后需要调用，初始化IO和初始化陶瓷片工作参数，初始化SysTick_Handler定时器中断为100us
 输入：WORK_PARA_struct*  设置的参数指针。mode 0:上电第一次初始化  1：更改工作参数	
**********************************************************/
void lib_init(WORK_PARA_struct* para,uint8_t mode); 

// 任务主循环需要调用
extern void lib_task(void);

// 必须放到100us定时器中断中执行
extern void lib_SysTick_task(void);
// 调用此接口启动工作，cur为工作电流，单位0.1mA，设为0则停止工作
extern void lib_work(uint16_t cur);

// 获取当前的WORK_PARA_struct数据
extern void lib_get_para(WORK_PARA_struct *pPara);

// 打印库里面的日志
extern void lib_work_log(void);

// 返回1表示正在打印追频日志，打印过程APP最好不要打印其他信息
// 打印库里面的追频日志,只有使能调试功能才有信息
extern uint8_t lib_fre_loging(void);

// 返回1表示库里正在追频，返回0表示库处于空闲状态
extern uint8_t lib_is_idle(void);

/**********************APP端可调用的mS定时************************/
// 获取系统1ms计数值,调用lib_init() 后会清零重新计数
extern uint32_t GetSysDelayCnt(void);

// 获取时间差值ms,返回系统时间-counter
extern uint32_t GetSysDelayAbs(uint32_t counter);

// 延时函数 mS，可以直接调用
extern void DelayMs(uint32_t x_ms);

// 判断时间是否到达。若时间达到则返回1 没达到时间返回0
// counter为计时器全局变量地址，若时间达到则会赋值为当前计数值
// delayMs为计时时间 mS
extern uint8_t  SysDelayU32Ms(uint32_t *counter, uint32_t delayMs);

/***********************APP端必须实现以下接口************************/
// 获取工作电流平均值 0.1mA，获取后APP需清掉以前的值
extern uint16_t app_get_atomi_cur(void);
// 获取MCU供电电压 1mV
extern uint16_t app_get_mcu_vol(void);
// 获取工作电压平均值0.1V，获取后APP需清掉以前的值。即使工作电压由硬件设定，也需要设置此函数，可以设为空函数
extern uint16_t app_get_atomi_vol(void);

//以下为调试串口需要使用到的函数。假如不用串口，可以设为空函数
// 重定向到串口发送
extern void MyPrintf(char *format,...); 
// 获取串口发送使能状态
extern uint8_t app_is_tx_enable(void);
// 获取串口发送状态
extern uint8_t app_is_txing(void);
#endif








