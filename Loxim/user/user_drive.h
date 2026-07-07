#ifndef __USER_DRIVE_H__
#define __USER_DRIVE_H__
#include "config.h"

#define 	OWN_I2C_ADDRESS  	0xB4

#define		CMD_AWAKE			0x10
#define 	CMD_START    		0x20	
#define		CMD_SET_PARA		0x30	
#define 	CMD_QUERY_PARA      0x40	
#define		CMD_GET_PARA		0x41
#define 	CMD_PAUSE 			0x50	
#define		CMD_STOP			0x60	
#define		CMD_QUERY_ALARM		0x70	
#define		CMD_ALARM			0x71
#define		CMD_NO_ALARM		0x72

#define		FRAME_HEADER		0xAA
#define		RX_BUF_MAX_LEN		32
#define		TX_BUF_MAX_LEN		32

#define		I2C_BUSY_TIMEOUT_MS		100

typedef struct
{
	uint8_t header;
	uint8_t cmd;
	uint8_t len;
	uint8_t data[8];
	uint8_t rev;
}I2C_FRAME_struct;

typedef struct
{
	volatile uint8_t rxBuffer[RX_BUF_MAX_LEN];
    volatile uint8_t txBuffer[TX_BUF_MAX_LEN];
	
	uint8_t txLen;
	volatile uint8_t txCount;
	volatile uint8_t rxCount;
	volatile uint8_t txReady:1;
	volatile uint8_t rxReady:1;
	volatile uint8_t wait_head:1;
	volatile uint8_t state:5;
	
	uint32_t busyTimer;
}I2C_DATA_struct;

typedef enum
{
	I2C_STATE_READY,
	I2C_STATE_BUSY_TX,
	I2C_STATE_BUSY_RX
}I2C_STATE_enum;

extern I2C_DATA_struct i2c_DataTCB;

/***************按键参数定义*****************/
#define KEY_DEBOUNCE_TIME      20      // 消抖时间 ms
#define KEY_LONG_TIME          1500    // 长按时间 ms，超过此时间触发长按
#define KEY_SHORT_MAX_TIME     500     // 短按最大时间 ms，超过视为长按

/***************按键事件定义*****************/
typedef enum
{
	KEY_EVENT_NONE,           // 无按键事件
	KEY_EVENT_SHORT_PRESS,    // 短按：切换档位
	KEY_EVENT_LONG_PRESS,     // 长按：开关机
}KeyEvent_enum;

void Drive_init(void);
void drive_task(void);

#endif
