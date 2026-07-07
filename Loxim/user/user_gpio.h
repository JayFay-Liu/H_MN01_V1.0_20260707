#ifndef __USER_GPIO_H__
#define __USER_GPIO_H__

#include "py32f002b_ll_gpio.h"
#include "py32f0xx_hal.h"

/***************LED硬件配置（避免循环包含）*****************/
#define LED1_PORT   GPIOA
#define LED1_PIN    LL_GPIO_PIN_0
#define LED2_PORT   GPIOA
#define LED2_PIN    LL_GPIO_PIN_2
// #define LED3_PORT   GPIOB
// #define LED3_PIN    LL_GPIO_PIN_1


enum {
    MY_GPIO_Mode_AIN       = 0x00,  ///< Analog input
    MY_GPIO_Mode_FLOATING ,         ///< Floating input
    MY_GPIO_Mode_IPD,               ///< Pull down input
    MY_GPIO_Mode_IPU,               ///< Pull up input
    MY_GPIO_Mode_Out_OD,            ///< Universal open drain output
    MY_GPIO_Mode_Out_PP,            ///< Universal push-pull output
    MY_GPIO_Mode_AF_OD,             ///< Multiplex open drain output
    MY_GPIO_Mode_AF_PP,             ///< Multiplexed push-pull output
} ;

void GPIO_SetMode(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint32_t GPIO_Mode);
void GPIO_SetAFPin(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Alternate);
uint32_t GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint32_t PinMask);
void mem_clr_u32(uint32_t* str, uint32_t len);
void mem_clr_u8(uint8_t* str, uint32_t len);
void init_all_task(void);
void PowerDownFunction(void);

/***************LED控制函数*****************/
void LED_Init(void);
void LED1_On(void);
void LED1_Off(void);
void LED2_On(void);
void LED2_Off(void);
void LED3_On(void);
void LED3_Off(void);
void LED_Update(uint8_t gearMode);  // 根据档位更新LED状态

#endif
