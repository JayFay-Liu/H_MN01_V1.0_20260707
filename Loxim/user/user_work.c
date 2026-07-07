#include "config.h"

SYS_WORK_struct  sysWorkTCB = {0};
RECORD_DATA_struct recordDataTCB = {0};

/***************以下接口函数不能删除，库里面需要用到*************/
// 此接口必须实现，供LX8201S.lib使用
uint16_t app_get_atomi_cur(void)
{
	return get_adc_data(CUR_ADC_enum,1);
}

// 此接口必须实现，供LX8201S.lib使用
uint16_t app_get_atomi_vol(void)
{
#if VP_CHANGE_EN==1
	return get_adc_data(VP_ADC_enum,1);
#else
	return 0;
#endif	
}

uint16_t app_get_mcu_vol(void)
{
	return get_adc_data(BAT_ADC_enum,1);
}

// 此中断函数必须定义，供LX8201S.lib使用
// 库里面已经初始化该中断为100us定时器
void SysTick_Handler(void)
{
	lib_SysTick_task();
}
/*******************************end********************************/

// mode:0停止工作  1:开始工作
void set_work_mode(uint8_t mode)
{
	switch(mode)
	{
		case 0:
			sysWorkTCB.gearMode = 0;
			pwrTCB.sleep = 1;
			LED_Update(0);  // 关机，熄灭所有LED
			break;
		
		case 1:
			sysWorkTCB.alarm_flg = 0;
			pwrTCB.sleep = 0;
			break;
	}
}

/*
更新档位参数
说明: 返回0则表示档位无变化或者关机
      返回1则表示档位有变化
*/
uint8_t get_gear_para() 
{ 
    if(sysWorkTCB.gearOld == sysWorkTCB.gearMode)  
    {
        return 0;
    }
	sysWorkTCB.gearOld = sysWorkTCB.gearMode;
	
    if(sysWorkTCB.gearMode == 1)
    {
		sysWorkTCB.setParaTCB.cur = GEAR1_MISTCUR;
		sysWorkTCB.workTime = GEAR1_WORK_TIME;  // 1档工作30分钟
    }
    else if(sysWorkTCB.gearMode == 2)
    {
		sysWorkTCB.setParaTCB.cur = GEAR2_MISTCUR;
		sysWorkTCB.workTime = GEAR2_WORK_TIME;  // 2档工作6小时
    }
	
	sysWorkTCB.workTimer = GetSysDelayCnt();
	LED_Update(sysWorkTCB.gearMode);  // 更新LED状态
    return 1;
}

void work_task(void)
{
	mist_cur_detect();
	
	switch(sysWorkTCB.state)
	{
		case 0: // 等待开始工作
			get_gear_para();
			if(sysWorkTCB.gearMode) 
			{
				lib_work(sysWorkTCB.setParaTCB.cur);
				sysWorkTCB.workTimer = GetSysDelayCnt();
				sysWorkTCB.state = 1;
			}
			break;
		case 1:// 工作中，等待定时结束
			if(get_gear_para())
			{
				// 档位切换，重新开始计时
				lib_work(sysWorkTCB.setParaTCB.cur); 
			}
			// 检测工作时长是否到达
			if(SysDelayU32Ms(&sysWorkTCB.workTimer, sysWorkTCB.workTime))
			{
				// 工作时长到达，关机
				lib_work(0);  
				sysWorkTCB.state = 0;
			}
			// 检测是否手动关机
			if(sysWorkTCB.gearMode == 0)
			{
				lib_work(0);  
				sysWorkTCB.state = 0;
			}
			break;		
	}
}

/* 陶瓷片状态检测 ： 开路 or 短路*/
void mist_cur_detect()
{
	static uint32_t getcur_timer;		
	static uint8_t shortcur_cnt = 0;
#if MIST_OPENCUR_DETECT==1	
	static uint8_t opencur_cnt = 0;
#endif	
	uint16_t cur_adc = 0;
	if(sysWorkTCB.alarm_flg
		|| pwrTCB.sleep == 1)
	{
		return ;
	}
	if(getcur_timer == 0)
	{
		getcur_timer = GetSysDelayCnt();
	} 
	else if(SysDelayU32Ms(&getcur_timer, MIST_CUR_DEC_PERIOD)) 
	{
		cur_adc = get_adc_data(CUR_ADC_enum,0);
		// 处理短路情况
		if (cur_adc >= MIST_CUR_MAX) 
		{
		#if MIST_OPENCUR_DETECT==1	
			opencur_cnt = 0;
		#endif				
			shortcur_cnt++;
			MyPrintf("cur_adc = %d\n",cur_adc);
			MyPrintf("**************shortcur_cnt = %d**************\n", shortcur_cnt);
			if(shortcur_cnt >= SHORT_CUR_DEC_COUNT) 
			{
				sysWorkTCB.gearMode = 0;
				sysWorkTCB.alarm_flg = 1;
				shortcur_cnt = 0;
			}
		}
#if MIST_OPENCUR_DETECT==1		
		else if(cur_adc <= MIST_CUR_MIN) 
		{
			shortcur_cnt = 0;
			if(sysWorkTCB.state == 1)
			{
				opencur_cnt++;
			}				
			if(opencur_cnt >= OPEN_CUR_DEC_COUNT)
			{
				sysWorkTCB.gearMode = 0;
				sysWorkTCB.alarm_flg = 1;
				opencur_cnt = 0;
			}
		}
#endif			
		else
		{
			shortcur_cnt = 0;
		#if MIST_OPENCUR_DETECT==1	
			opencur_cnt = 0;
		#endif	
		}
	}		

}

void work_init(void)
{
	mem_clr_u32((uint32_t*)&sysWorkTCB, sizeof(sysWorkTCB)/4);
	sysWorkTCB.workTime = 0xFFFFFFFF;
#if I2C_DRIVE_EN==1	
	read_data_flash();
#else
	sysWorkTCB.setParaTCB.fre = ATOMI_FRE;
	#if UART0_EN==1
	sysWorkTCB.setParaTCB.fre = sysWorkTCB.setParaTCB.fre+0x8000;
	#endif	
	#if VP_CHANGE_EN == 0
	sysWorkTCB.setParaTCB.vol = 0;
	#else
	sysWorkTCB.setParaTCB.vol = ATOMI_VOLT;
	#endif
	sysWorkTCB.setParaTCB.pwm = ATOMI_PWM_MIN;
#endif	
	sysWorkTCB.setParaTCB.frePeriod = FIND_FRE_PERIOD_S;
}

void alarm_led_handler()
{

}


#if SAVE_DATA_FLASH == 1
/*
将数据写入flash
输入:	
		buf为数据的首地址
		addr 为flash首地址
		bufLen 为数据byte数需4byte对齐
输出:
		0 成功 
		1 传入参数不对
        3 擦除失败
        4 写入失败
*/
uint8_t  write_data_to_flash(uint32_t *buf, uint32_t addr, uint32_t bufLen)
{
    uint8_t ret=0;
    uint8_t pageNum;
	uint32_t PAGEError = 0;
	FLASH_EraseInitTypeDef EraseInitStruct = {0};

    if(addr < 0x8000000 || (addr+bufLen) > (0x8000000+(32<<10)) ||\
        (addr%FLASH_PAGE_SIZE) != 0 || (bufLen&0x3) != 0\
	  )
	{
		return 1;
	}
		
    pageNum = ((bufLen+FLASH_PAGE_SIZE-1)/FLASH_PAGE_SIZE);

    /* Unlock the Flash Bank1 Program Erase controller */
	HAL_FLASH_Unlock();
	EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGEERASE;        
	EraseInitStruct.PageAddress = addr;            
	EraseInitStruct.NbPages  = pageNum;     
	if (HAL_FLASHEx_Erase(&EraseInitStruct, &PAGEError) != HAL_OK)  
	{
		ret = 3;
		goto exit_write_data_to_flash;
	}    
    while(pageNum--)
    {   
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_PAGE, addr, buf) != HAL_OK)
		{
			ret = 4;
			goto exit_write_data_to_flash;
		}
		buf += (FLASH_PAGE_SIZE>>2);
		addr += FLASH_PAGE_SIZE;
    }
exit_write_data_to_flash:
	HAL_FLASH_Lock();
    return ret;
}

/*
将数据从flash 读出来

输入: 
		buf为接收数据的首地址
		addr 为flash首地址
		bufLen 为数据byte数

输出:
		0 成功 
		1 传入参数不对
*/
uint8_t  read_data_from_flash(uint32_t *buf, uint32_t addr, uint32_t bufLen)
{
    uint32_t  j;
		
    if(addr < 0x8000000 || (addr+bufLen) > (0x8000000+(32<<10)) ||\
        (addr%FLASH_PAGE_SIZE) != 0 || (bufLen&0x3) != 0\
      )
	 {
		 return 1;
	 }
    for(j = 0; j < bufLen; j +=4)
    {
        *buf++ = (*(__IO uint32_t*) addr);
        addr +=4;
    }
    return 0;
}

//前提:校验和字段在data的最后一个uint32_t字段
uint32_t calculate_checksum(const void *data, uint16_t data_size)
{
    const uint8_t *ptr = (uint8_t*)data;
    uint32_t sum = 0;
    
    for (uint16_t i = 0; i < data_size - sizeof(uint32_t); i++) 
	{
        sum += ptr[i];
    }
    return ~sum; 
}

/*
读取并验证Flash数据
输入: 
		data 	为读取数据的首地址
		addr 	为读取flash首地址
输出:
		0 		成功 
		1 		读取失败
		2 		校验失败
*/
uint8_t read_verify_flash(void *data, uint32_t addr, uint16_t size)
{
    if(read_data_from_flash((uint32_t*)data, addr, size) != 0) 
	{
        return 1;
    }
    uint32_t stored_checksum = *((uint32_t*)((uint8_t*)data + (size - sizeof(uint32_t))));
    uint32_t checksum = calculate_checksum(data, size);
    if (stored_checksum != checksum)
	{
        return 2;
    }
    return 0;
}
#endif

uint8_t save_data_to_flash(void)
{
#if SAVE_DATA_FLASH == 1	
	recordDataTCB.setParaTCB = sysWorkTCB.setParaTCB;
	
	recordDataTCB.checksum = calculate_checksum(&recordDataTCB, sizeof(RECORD_DATA_struct));
	
	for(uint8_t i = 0; i < FLASH_RECORD_PAGENUM; i++)
	{
		uint8_t ret = write_data_to_flash((uint32_t*)&recordDataTCB, (FLASH_RECORD_ADDR+128*i), sizeof(recordDataTCB));
		if(ret != 0)
		{
			return 0;
		}	
	}
	return 1;		
#endif		
}


uint8_t read_data_flash(void)
{		
#if SAVE_DATA_FLASH
	RECORD_DATA_struct primaryData[FLASH_RECORD_PAGENUM] = {0};
	for(uint8_t i = 0; i < FLASH_RECORD_PAGENUM; i++)
	{
		uint8_t ret = read_verify_flash((uint32_t*)(&primaryData[i]), (FLASH_RECORD_ADDR + 128*i),sizeof(RECORD_DATA_struct));
		if(ret == 0)
		{
			sysWorkTCB.setParaTCB = primaryData[i].setParaTCB;	
			return 0;
		}
		else if(ret == 1)
		{
//			MyPrintf("read data from %d page flash failed\n", i);
		}
		else if(ret == 2)
		{
//			MyPrintf("\r\n%d page is no data!\n",i);
		}
	}
	return 1;
#else
	return 1;
#endif	
}
