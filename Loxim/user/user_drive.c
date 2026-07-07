#include "config.h"

I2C_DATA_struct i2c_DataTCB = {0};

#if I2C_DRIVE_EN==0
/* 按键状态机 */
typedef enum {
    KEY_STATE_IDLE,       // 空闲状态，等待按键
    KEY_STATE_DEBOUNCE,   // 消抖中
    KEY_STATE_PRESSED,    // 按键已确认按下
    KEY_STATE_LONG_WAIT,  // 等待长按判定或释放
} KeyState_enum;

static KeyState_enum keyState = KEY_STATE_IDLE;
static uint32_t keyPressTime = 0;      // 按下时刻
//static uint8_t longPressHandled = 0;    // 长按是否已处理

uint8_t getSlave1KeySta(void);
#endif

static void Drive_Config(void)
{
#if I2C_DRIVE_EN==1	
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C1);
	
	I2C_SCL_PIN_CFG;
	I2C_SDA_PIN_CFG;
	
	LL_I2C_DeInit(I2C1);
	
	LL_I2C_InitTypeDef I2C_InitStruct = {0};
	I2C_InitStruct.ClockSpeed      = 100000;
	I2C_InitStruct.DutyCycle       = LL_I2C_DUTYCYCLE_16_9;
	I2C_InitStruct.OwnAddress1     = OWN_I2C_ADDRESS;
	I2C_InitStruct.TypeAcknowledge = LL_I2C_ACK;
	LL_I2C_Init(I2C1, &I2C_InitStruct);
	
	LL_I2C_DisableBitPOS(I2C1);
	
	LL_I2C_EnableIT_EVT(I2C1);
	LL_I2C_EnableIT_BUF(I2C1);
	LL_I2C_EnableIT_ERR(I2C1);
	
	NVIC_SetPriority(I2C1_IRQn, 0);
	NVIC_EnableIRQ(I2C1_IRQn);
	
#else
	SLAVE1_PIN_CFG;
	// SLAVE2_PIN_CFG;
#endif	
}

void Drive_init()
{
	mem_clr_u32((uint32_t*)&i2c_DataTCB, sizeof(i2c_DataTCB)/4);
#if I2C_DRIVE_EN==0
	keyState = KEY_STATE_IDLE;
//	longPressHandled = 0;
#endif	
	Drive_Config();
}

uint8_t getSlave1KeySta(void)
{
#if I2C_DRIVE_EN==0
	return SLAVE1_DATA;
#else
	return 0;
#endif	
}

/* 处理按键事件 */
static void key_event_handler(KeyEvent_enum event)
{
    if(event == KEY_EVENT_SHORT_PRESS)
    {
        // 短按切换档位：1档 -> 2档 -> 1档
        if(sysWorkTCB.gearMode == 0)
        {
            // 待机时短按无效
        }
        else
        {
            sysWorkTCB.gearMode = (sysWorkTCB.gearMode == 1) ? 2 : 1;
            LED_Update(sysWorkTCB.gearMode);
        }
    }
    else if(event == KEY_EVENT_LONG_PRESS)
    {
        if(sysWorkTCB.gearMode == 0)
        {
            // 关机状态，长按开机（默认1档）
            sysWorkTCB.gearMode = 1;
            LED_Update(sysWorkTCB.gearMode);
            set_work_mode(1);
        }
        else
        {
            // 工作状态，长按关机
            LED_Update(0);
            set_work_mode(0);
        }
    }
}

/* 按键扫描任务 - 改进版，带消抖和可靠的长按检测 */
void drive_task(void)
{
#if I2C_DRIVE_EN==0
    static uint32_t debounceStartTime = 0;
    uint8_t keyLevel = getSlave1KeySta();  // 0=按下, 1=松开
    
    switch(keyState)
    {
        case KEY_STATE_IDLE:
            // 等待按键按下
            if(keyLevel == 0)  // 按键按下
            {
                keyState = KEY_STATE_DEBOUNCE;
                debounceStartTime = GetSysDelayCnt();
            }
            break;
            
        case KEY_STATE_DEBOUNCE:
            // 等待消抖完成
            if(keyLevel == 1)
            {
                // 消抖期间松开了，当作抖动处理
                keyState = KEY_STATE_IDLE;
            }
            else if(GetSysDelayAbs(debounceStartTime) >= KEY_DEBOUNCE_TIME)
            {
                // 消抖完成，确认按键有效
                keyState = KEY_STATE_PRESSED;
                keyPressTime = GetSysDelayCnt();
//                longPressHandled = 0;
            }
            break;
            
        case KEY_STATE_PRESSED:
            // 按键已确认，等待长按判定或释放
            if(keyLevel == 1)
            {
                // 按键释放，判定为短按
                uint32_t pressDuration = GetSysDelayAbs(keyPressTime);
                if(pressDuration < KEY_SHORT_MAX_TIME)
                {
                    key_event_handler(KEY_EVENT_SHORT_PRESS);
                }
                // 超过短按最大时间也不处理（当作长按但已松手）
                keyState = KEY_STATE_IDLE;
            }
            else
            {
                // 按键仍按下，等待长按时间
                if(GetSysDelayAbs(keyPressTime) >= KEY_LONG_TIME)
                {
                    // 长按触发
                    key_event_handler(KEY_EVENT_LONG_PRESS);
//                    longPressHandled = 1;
                    keyState = KEY_STATE_LONG_WAIT;  // 切换到等待松手状态
                }
            }
            break;
            
        case KEY_STATE_LONG_WAIT:
            // 长按已触发，等待按键释放
            if(keyLevel == 1)
            {
                // 松手了，回到空闲
                keyState = KEY_STATE_IDLE;
            }
            // 如果继续按着，保持等待，不重复触发
            break;
    }
#else
    process_i2c_data();
#endif
}

#if I2C_DRIVE_EN==1
void Slave_IRQCallback(void)
{
    if((LL_I2C_IsActiveFlag_ADDR(I2C1)) && (LL_I2C_IsEnabledIT_EVT(I2C1)))
    {
        uint8_t dir = LL_I2C_GetTransferDirection(I2C1);
        LL_I2C_ClearFlag_ADDR(I2C1);
        
        LL_I2C_EnableIT_BUF(I2C1);
        if(dir)
        {
            if(i2c_DataTCB.txReady == 1)
            {
                i2c_DataTCB.txReady = 0;
                i2c_DataTCB.txCount = 0;
                i2c_DataTCB.state = I2C_STATE_BUSY_TX;
            }
            else
            {
                i2c_DataTCB.txLen = 1;
                i2c_DataTCB.txCount = 0;
                i2c_DataTCB.txBuffer[0] = 0xFF;
                i2c_DataTCB.state = I2C_STATE_BUSY_TX;                    
            }
        }
        else
        {
            i2c_DataTCB.txReady = 0;
            i2c_DataTCB.wait_head = 0;
            i2c_DataTCB.rxCount = 0;
            i2c_DataTCB.rxReady = 0;
            i2c_DataTCB.state = I2C_STATE_BUSY_RX;
        }
    }
    
    else if(i2c_DataTCB.state == I2C_STATE_BUSY_TX)
    {
        if(LL_I2C_IsActiveFlag_TXE(I2C1) && LL_I2C_IsEnabledIT_BUF(I2C1))
        {
            if(i2c_DataTCB.txCount < i2c_DataTCB.txLen)
            {
                LL_I2C_TransmitData8(I2C1, i2c_DataTCB.txBuffer[i2c_DataTCB.txCount++]);
                if(i2c_DataTCB.txCount == i2c_DataTCB.txLen)
                {
                    i2c_DataTCB.txReady = 0;
                    LL_I2C_DisableIT_BUF(I2C1);
                }
            }
            else
            {
                LL_I2C_TransmitData8(I2C1, 0xFF);
                i2c_DataTCB.txReady = 0;
                LL_I2C_DisableIT_BUF(I2C1);
            }
        }
    }
    else if(i2c_DataTCB.state == I2C_STATE_BUSY_RX)
    {
        if((LL_I2C_IsActiveFlag_RXNE(I2C1) 
                && LL_I2C_IsEnabledIT_BUF(I2C1) 
                && LL_I2C_IsActiveFlag_BTF(I2C1) == 0)
                || (LL_I2C_IsActiveFlag_BTF(I2C1) && LL_I2C_IsEnabledIT_EVT(I2C1)))
        {
            uint8_t data = LL_I2C_ReceiveData8(I2C1);
            if(i2c_DataTCB.wait_head == 0)
            {
                if(data == FRAME_HEADER)
                {
                    i2c_DataTCB.rxCount = 1;
                    i2c_DataTCB.rxBuffer[0] = FRAME_HEADER;
                    i2c_DataTCB.wait_head = 1;
                }
            }
            else if(i2c_DataTCB.wait_head == 1)
            {
                if(i2c_DataTCB.rxCount < RX_BUF_MAX_LEN)
                {
                    i2c_DataTCB.rxBuffer[i2c_DataTCB.rxCount++] = data;
                }
            }
        }
    }
}
    
void Slave_IRQCallback_NACK(void)
{
    if((LL_I2C_IsActiveFlag_AF(I2C1) == 1) && (LL_I2C_IsEnabledIT_ERR(I2C1) == 1))
    {
        LL_I2C_ClearFlag_AF(I2C1);
        if((i2c_DataTCB.txCount == i2c_DataTCB.txLen) && (i2c_DataTCB.state == I2C_STATE_BUSY_TX))
        {
            i2c_DataTCB.state = I2C_STATE_READY;
            i2c_DataTCB.txReady = 0;
        }
    }
    else if((LL_I2C_IsActiveFlag_BERR(I2C1) == 1) && (LL_I2C_IsEnabledIT_ERR(I2C1) == 1))
    {
        LL_I2C_ClearFlag_BERR(I2C1);
        i2c_DataTCB.state = I2C_STATE_READY;
        i2c_DataTCB.txReady = 0;
        i2c_DataTCB.rxReady = 0;
        i2c_DataTCB.wait_head = 0;
        i2c_DataTCB.rxCount = 0;
        i2c_DataTCB.txCount = 0;
    }
}

void make_frame(WORK_PARA_struct* para, I2C_FRAME_struct* frame)
{
    frame->header = FRAME_HEADER;
    frame->cmd = CMD_GET_PARA;
    frame->len = 8;
    frame->data[0] = para->fre & 0xFF;
    frame->data[1] = (para->fre >> 8) & 0xFF;
    frame->data[2] = para->cur & 0xFF;
    frame->data[3] = (para->cur >> 8) & 0xFF;
    frame->data[4] = para->pwm;
    frame->data[5] = (para->vol >> 8) & 0xFF;
    frame->data[6] = para->vol & 0xFF;
}

void prepareResponseData(void) 
{
    lib_get_para(&sysWorkTCB.getparaTCB);
    make_frame(&sysWorkTCB.getparaTCB, (I2C_FRAME_struct*)i2c_DataTCB.txBuffer);
    i2c_DataTCB.txLen = sizeof(I2C_FRAME_struct);
    i2c_DataTCB.txCount = 0;
    i2c_DataTCB.txReady = 1;
}

void process_i2c_data(void)
{
    if(i2c_DataTCB.rxReady == 0)
    {
        return ;
    }
    uint8_t buf[RX_BUF_MAX_LEN] = {0}; 
    uint8_t rxLen = i2c_DataTCB.rxCount;
    NVIC_DisableIRQ(I2C1_IRQn);
    for(uint8_t i = 0; i < rxLen; i++) 
    {
        buf[i] = i2c_DataTCB.rxBuffer[i];
        i2c_DataTCB.rxBuffer[i] = 0;
    }
    i2c_DataTCB.rxCount = 0;
    i2c_DataTCB.rxReady = 0;
    NVIC_EnableIRQ(I2C1_IRQn);
    
    switch(buf[1])
    {
        case CMD_AWAKE:
            pwrTCB.sleep = 0;
            break;
        
        case CMD_QUERY_ALARM:
            i2c_DataTCB.txBuffer[0] = FRAME_HEADER;
            i2c_DataTCB.txBuffer[1] = (sysWorkTCB.alarm_flg == 1) ? CMD_ALARM:CMD_NO_ALARM;
            i2c_DataTCB.txLen = 2;
            i2c_DataTCB.txCount = 0;
            i2c_DataTCB.txReady = 1;
            break;
        
        case CMD_START: 
            sysWorkTCB.gearMode = 1;
            break;
            
        case CMD_SET_PARA:  
            sysWorkTCB.setParaTCB.fre = (buf[4] << 8) | buf[3];
            sysWorkTCB.setParaTCB.cur = (buf[6] << 8) | buf[5];
            sysWorkTCB.setParaTCB.pwm = buf[7];
            #if VP_CHANGE_EN==1
            sysWorkTCB.setParaTCB.vol = (buf[8] << 8)| buf[9]; 
            #else
            sysWorkTCB.setParaTCB.vol = 0;
            #endif
        
            #if UART0_EN==1
            sysWorkTCB.setParaTCB.fre = sysWorkTCB.setParaTCB.fre+0x8000;
            #endif    
            save_data_to_flash();
            lib_init(&sysWorkTCB.setParaTCB,1);
            break;   
        
        case CMD_QUERY_PARA: 
            prepareResponseData();
            break;
        
        case CMD_PAUSE: 
            sysWorkTCB.gearMode = 0;
            break;
        
        case CMD_STOP: 
            set_work_mode(0);
            break;
    }
}

void I2C1_IRQHandler(void)
{
    Slave_IRQCallback();
    Slave_IRQCallback_NACK();
}
#endif
