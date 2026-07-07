#include "config.h"

int32_t main(void)
{
    init_all_task();
    
    while(1)
    {
		uart0_task();
		adc_task();
		drive_task();
		work_task();
		lib_task();
		power_task();
    }	
}



