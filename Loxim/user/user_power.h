#ifndef __USER_POWER_H__
#define __USER_POWER_H__

#include "config.h"
#include <stdio.h>

typedef struct{
    uint8_t sleep;            // 休眠标志1则休眠   0不休眠
	uint8_t rev1;
	uint16_t rev2;
	uint32_t timer;
}POWER_TCB_struct;

extern POWER_TCB_struct  pwrTCB;

void power_init(void);
void  power_task(void);
#endif

