#ifndef __USER_WORK_H__
#define __USER_WORK_H__

#include "config.h"

typedef struct
{
	uint8_t  state;
	uint8_t  geardata;				
	uint8_t  gearMode;				
	uint8_t  gearOld:4;	
	uint8_t  alarm_flg:1;			
	uint8_t  mistCurUpd:1;		
	uint8_t  rev:2;				
	
	
	WORK_PARA_struct getparaTCB;
	WORK_PARA_struct setParaTCB;
	
	uint32_t workTimer;			
	uint32_t workTime;          
	uint32_t stopTime;          
}SYS_WORK_struct;

typedef struct
{
	WORK_PARA_struct setParaTCB;
	uint32_t checksum;
}RECORD_DATA_struct;

extern SYS_WORK_struct  sysWorkTCB;

void work_init(void);
void set_work_mode(uint8_t mode);
void mist_cur_detect(void);
void work_task(void);
uint8_t read_data_flash(void);
uint8_t save_data_to_flash(void);
#endif








