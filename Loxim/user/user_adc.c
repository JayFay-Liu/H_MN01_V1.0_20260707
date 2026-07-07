#include "config.h"

#define	 FILTER_ADC_SUM_CNT_MAX         60000    // 平均值最大求和次数
#define  ADC_AVR_EXP             		2        // ADC采样周期数的次方数


#ifdef   USER_ADC_EN
uint16_t filterAdcValue[END_ADC_enum];  		 // 存放滤波后的电流值0.1mA和电压值0.1V
uint32_t AdcValue[1<<ADC_AVR_EXP][END_ADC_enum];
uint32_t filterAdcValueSum[END_ADC_enum];
uint16_t filterAdcValueSumCnt[END_ADC_enum];
volatile uint8_t bAdcCnt = 0;       			 // 计数ADC通道
volatile uint8_t bAdcCyclCnt = 0;   			 // 计数ADC循环次数
volatile uint8_t bAdcFinish = 0;

static void APP_AdcCalibrate(void)
{
	if (LL_ADC_IsEnabled(ADC1) == 0)
	{
		/* Enable ADC calibration */
		LL_ADC_StartCalibration(ADC1);

		while (LL_ADC_IsCalibrationOnGoing(ADC1) != 0)
		{
		}
		/* The delay between the end of ADC calibration and ADC enablement is at least 4 ADC clocks */
		DelayMs(1);
	}
}

static void APP_AdcConfig(void)
{
	__IO uint32_t wait_loop_index = 0;
	LL_ADC_InitTypeDef ADC_Init = {0};
	LL_ADC_REG_InitTypeDef LL_ADC_REG_InitType = {0};

	/* Enable ADC clock */
	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_ADC1);

	/* Initialize partical features of ADC instance */
	ADC_Init.Clock=LL_ADC_CLOCK_SYNC_PCLK_DIV8;
	ADC_Init.DataAlignment=LL_ADC_DATA_ALIGN_RIGHT;
	ADC_Init.LowPowerMode=LL_ADC_LP_MODE_NONE;
	ADC_Init.Resolution=LL_ADC_RESOLUTION_12B;
	LL_ADC_Init(ADC1,&ADC_Init);
	/* Sampling time 239.5 ADC clock cycles */
	LL_ADC_SetSamplingTimeCommonChannels(ADC1, LL_ADC_SAMPLINGTIME_71CYCLES_5);

	/* Initialize partical features of ADC instance */
	LL_ADC_REG_InitType.ContinuousMode=LL_ADC_REG_CONV_CONTINUOUS;//LL_ADC_REG_CONV_SINGLE;
	LL_ADC_REG_InitType.Overrun=LL_ADC_REG_OVR_DATA_OVERWRITTEN;
	LL_ADC_REG_InitType.SequencerDiscont=LL_ADC_REG_SEQ_DISCONT_DISABLE;
	LL_ADC_REG_InitType.TriggerSource=LL_ADC_REG_TRIG_SOFTWARE;
	LL_ADC_REG_Init(ADC1,&LL_ADC_REG_InitType);

	/* Set internal channel that connected to VrefInt as conversion channel */
	LL_ADC_REG_SetSequencerChannels(ADC1,ADC_CHANNEL_ALL);
	/* Enable internal conversion channel */
	LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1),LL_ADC_PATH_INTERNAL_VREFINT);

	/* Delay for VREFINT stabilization time */
	wait_loop_index = ((LL_ADC_DELAY_VREFINT_STAB_US * (SystemCoreClock / (100000 * 2))) / 10);
	while(wait_loop_index != 0)
	{
		wait_loop_index--;
	}

	/* Enable EOC IT */
	LL_ADC_EnableIT_EOC(ADC1);
	LL_ADC_EnableIT_EOS(ADC1);

	NVIC_SetPriority(ADC_COMP_IRQn, 0);
	NVIC_EnableIRQ(ADC_COMP_IRQn);
}

static void adc_channelInit(void)
{
	LL_ADC_Reset(ADC1);
	APP_AdcConfig();
	APP_AdcCalibrate();
	LL_ADC_Enable(ADC1);
}

static void adc_gpio_init(void)
{
	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
	LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
	ADC_GPIO_CFG;
}
#endif

static uint16_t get_arg_value(uint8_t adc_eunm)
{ 
#ifdef USER_ADC_EN
    uint16_t value;
    
    if(filterAdcValueSumCnt[adc_eunm] > 0)
    {
        value = (filterAdcValueSum[adc_eunm]/filterAdcValueSumCnt[adc_eunm]);
        filterAdcValueSum[adc_eunm] = 0;
        filterAdcValueSumCnt[adc_eunm] = 0;
    }
    else
    {
        value = filterAdcValue[adc_eunm];
    }

    return value;
#else 
		return 0;
#endif
}

void adc_init(void)
{
#ifdef  USER_ADC_EN
    adc_gpio_init();
    adc_channelInit();
    for(uint8_t i = 0; i < END_ADC_enum; i++)
    {
        filterAdcValueSumCnt[i] = 0;
        filterAdcValueSum[i] = 0;
    }
	bAdcFinish = 0;
	bAdcCyclCnt = 0;
	bAdcCnt = 0;
	DelayMs(2);
	LL_ADC_REG_StartConversion(ADC1);
#endif
}



/*采集电池电压和驱动电流ADC*/
void adc_task(void)	
{
#ifdef  USER_ADC_EN
    uint8_t i,j;
	uint32_t mcuVDD;
	
    if(bAdcFinish == 0)
        return;

	bAdcFinish = 0;

    /*     只处理相邻二次状态一致的数据，避免启动和停止数据交叉*/
    for(i=0; i<END_ADC_enum; i++)
	{
		filterAdcValue[i] = 0;
		for(j=0; j<(1<<ADC_AVR_EXP); j++)
		{
			filterAdcValue[i] += AdcValue[j][i];
		}
		filterAdcValue[i] = (filterAdcValue[i]>>ADC_AVR_EXP);
	}

	/*计算内部自检电压(4095* 1200/adc) mV 4915200*/  
	mcuVDD = 4915200/filterAdcValue[BAT_ADC_enum];
	filterAdcValue[BAT_ADC_enum] = mcuVDD;

	/*计算驱动电流0.1mA*/
	filterAdcValue[CUR_ADC_enum] = ((filterAdcValue[CUR_ADC_enum]*mcuVDD*100/ATOMI_CUE_K)>>12);
	
	/*计算VP反馈点电压0.1V */
	#if VP_CHANGE_EN==1
	filterAdcValue[VP_ADC_enum] = ((filterAdcValue[VP_ADC_enum]*mcuVDD*19/100)>>12);	
	#endif
	for(i=0; i<END_ADC_enum; i++)
	{
		if(filterAdcValueSumCnt[i] >= FILTER_ADC_SUM_CNT_MAX)
		{
			filterAdcValueSumCnt[i] = 0;
			filterAdcValueSum[i] = 0;
		}
		else
		{
			filterAdcValueSum[i] += filterAdcValue[i];
			filterAdcValueSumCnt[i]++;
		}
	}
	//	LL_ADC_Enable(ADC1);
	LL_ADC_REG_StartConversion(ADC1);
#endif
}


/*******************************************
获取计算后的采样值
输入:  
		mode=0当前值
        mode=1平均值
*******************************************/
uint16_t get_adc_data(ADC_DATA_enum adcEnum, uint8_t mode)
{
#ifdef  USER_ADC_EN
    if(mode == 1)
    {
        return (uint16_t)(get_arg_value(adcEnum));
    }
    else
    {
        return (uint16_t)(filterAdcValue[adcEnum]);
    }
#else
    return 0;
#endif
}

void ADC_COMP_IRQHandler(void)
{
#ifdef  USER_ADC_EN
	// 6M     71CYCLES_5  25us
	// 1.5M   71CYCLES_5  100us
	uint8_t bOver = 0;
	if(LL_ADC_IsActiveFlag_OVR(ADC1) != 0)
	{
		bOver = 1;
        LL_ADC_ClearFlag_OVR(ADC1);
	}
	
	/* Check if the interrupt is triggered by EOC */
	if(LL_ADC_IsActiveFlag_EOC(ADC1) != 0)
	{
		/* Clear ADC EOC IT flag */
		LL_ADC_ClearFlag_EOC(ADC1);

		if(bAdcCnt >= END_ADC_enum)
		{ 
			// 不应该出现
		}			
		else
		{
			if(bOver == 1)
			{
				LL_ADC_REG_ReadConversionData12(ADC1);
			}
			else
			{
				AdcValue[bAdcCyclCnt][bAdcCnt] = LL_ADC_REG_ReadConversionData12(ADC1);
			}
		bAdcCnt++;
			
		}		
	}

	if(LL_ADC_IsActiveFlag_EOS(ADC1) != 0)
	{
		/* Clear ADC EOS IT flag */
		LL_ADC_ClearFlag_EOS(ADC1);
		bAdcCyclCnt++;
		bAdcCnt = 0;
		if(bAdcCyclCnt >= (1<<ADC_AVR_EXP))
		{ 
			// 会自动停止
			bAdcFinish = 1;
			bAdcCyclCnt = 0;
		}
		else
		{
			LL_ADC_REG_StartConversion(ADC1);
		}
	}	
	if(LL_ADC_IsActiveFlag_AWD(ADC1) != 0)
	{
		LL_ADC_ClearFlag_AWD(ADC1);
	}
#endif		
}
