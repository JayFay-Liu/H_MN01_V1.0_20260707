#include "config.h"

POWER_TCB_struct  pwrTCB = {0};

void power_init(void)
{
	pwrTCB.timer = GetSysDelayCnt();
	pwrTCB.sleep = 1;
}


static void enter_sleep_mode(void)
{
    PowerDownFunction();    
	init_all_task();
}

/*Function for Power management*/
void power_task(void)
{		
#if I2C_DRIVE_EN==1	
	if(pwrTCB.sleep == 0
		|| (pwrTCB.sleep == 1 && I2C_SCL_PIN_DATA == 0))	
#elif GEAR_SUM==1
	if(pwrTCB.sleep == 0
		|| (SLAVE1_DATA == SLAVE1_ON))
#else	
	if(pwrTCB.sleep == 0
		|| (SLAVE1_DATA == SLAVE1_ON)		
		|| (SLAVE2_DATA == SLAVE2_ON))
#endif	
	{		
		pwrTCB.timer = GetSysDelayCnt();
	}
	else if(GetSysDelayAbs(pwrTCB.timer) > 200)   
	{		
		sysWorkTCB.alarm_flg = 0; 
		MyPrintf("power off!\r\n");
		wait_tx_end();   
		enter_sleep_mode();
	}
}

