#ifndef __USER_ADC__
#define __USER_ADC__

#include "config.h"

#define  USER_ADC_EN

typedef enum
{
	#if VP_CHANGE_EN==1
	VP_ADC_enum,					//PB1 升压电压
	#endif
	CUR_ADC_enum,       			//PA6 工作电流
	BAT_ADC_enum,       			//内部电压自检
	END_ADC_enum,  
}ADC_DATA_enum;

// 若需要添加ADC管脚此处需要添加对应通道

#if VP_CHANGE_EN==1
#define  ADC_CHANNEL_ALL        (LL_ADC_CHANNEL_0 | LL_ADC_CHANNEL_3 | LL_ADC_CHANNEL_VREFINT)
#define  ADC_GPIO_CFG           {LL_GPIO_SetAFPin_0_7(GPIOB, LL_GPIO_PIN_1 , MY_GPIO_Mode_AIN);\
									LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_6 , MY_GPIO_Mode_AIN);}	// 检测工作电流，不可去掉
#else
#define  ADC_CHANNEL_ALL        (LL_ADC_CHANNEL_3 | LL_ADC_CHANNEL_VREFINT)
#define  ADC_GPIO_CFG           {LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_6 , MY_GPIO_Mode_AIN);}	// 检测工作电流，不可去掉
										
#endif

	
	
extern volatile uint8_t bAdcFinish;
void adc_init(void);
void adc_task(void);
uint16_t get_adc_data(ADC_DATA_enum adcEnum, uint8_t mode);

#endif








