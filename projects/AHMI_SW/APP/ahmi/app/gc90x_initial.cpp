////////////////////////////////////////////////////////////////////////////////
// Company:
// Engineer:     AHMI
//
// Create Date:   2015/11/17
// File Name:     main.c
// Project Name:  AHMISimulator
//
// Revision:
// Revision 2.00 - File Created 2015/11/17 by...
// Revision 2.02 - add the modbus definition
// Additional Comments:
//    in 2.00, add the canvas initiation
//
////////////////////////////////////////////////////////////////////////////////
#include <stdio.h>
#include <rtthread.h>
#include "publicInclude.h"
#include "AHMIInterface.h"
#include "writeTexture.h"

#include "gc90x_initial.h"
#include "display_reg.h"
#include "gc90x_ahmi.h"
#include "gc90x_flash.h" 
//#include "gc90x_wdg2.h" 

#include "MidTimer.h"
#include "AHMITouch.h"
#include "TouchTask.h"
#include "tagclass.h"
#include "gc90x_shmemmanage.h"
#include "gc90x_shmemCB.h"
//#include "gc90x_sdram_bist.h"
//#include "MidUART.h"
#include "ParsePara.h"
#include "ITM1c1.h"
#include "csi_hal_core.h"
#include "csi_hal_driver_flash.h"
//#include "AHMIFS/ahmifs.h"
#include "screencast.h"
#include "ABdriver.h"

/* Keep stage tracing independent of variadic formatting while diagnosing UART output. */
static void TouchDebug_HardwareStage(const char *stage)
{
    rt_kputs("[TPDBG-HW] ");
    rt_kputs(stage);
    rt_kputs("\r\n");
}

extern ConfigInfoClass ConfigData;
extern QueueManageInfo queueManage2;

extern AHMITimerHandle hTimer0;
extern AHMITimerHandle hTimer1;

void Timer0Init(void);
//void Timer1Init(void);
//void Timer5Init(void);
//void Timer6Init(void);
//void Timer7Init(void);
//void Timer8Init(void);
//void Timer9Init(void);

extern uint32_t AHMIDone_fps;
extern uint32_t TextureFlashType;
extern uint32_t TouchScreenType;
extern uint32_t flag_Calibration;

//extern uint32_t SizeOfDisplayBuffer;        // the size of display buffer, used to change buffer
//extern uint32_t StartAddrOfDisplayBuffer;   // the start address of display buufer
//extern uint32_t SizeOfCVBSBuffer;           // the size of cvbs buffer, used to change cvbs
//extern uint32_t StartAddrOfCVBS0Even;       //the start address of cvbs
//extern uint32_t StartAddrOfCVBS0Odd;        //the start address of cvbs
//extern uint32_t SizeOfSoundBuffer;			// the size of sound buffer
//extern uint32_t StartAddrOfSoundBuffer;   	// the start address of sound buufer
extern u32 SDRAM_IS_32MB;
uint32_t SDRAMStartAddr = 0x20000000;
//uint32_t gSDRAMSize = 0xD00000;
uint32_t SDRAMStopAddrForSound = 0;

uint32_t BacklightWaitOn = 1;
uint32_t BacklightNormalBrightness = 80;
uint32_t BacklightWaitBrightness = 10;
uint32_t BacklightWaitDuration = 1000;  //1000 * 10 ms

uint32_t BacklightPWMFrequence = BACKLIGHTPWMFRE;
uint32_t BacklightCurrentBrightness = 0;

uint32_t BuzzerStatus = 0;
uint32_t BuzzerFrequence = 3000;
uint32_t BuzzerDuty = 3499;
uint32_t BuzzerDutyDiv = 6999;
uint32_t BuzzerDuration = 10;       //10 * 10 ms
uint32_t TouchSound = 1;
uint32_t AHMIOutputRotation = DEGREE0;
uint32_t BacklightPWMEnable = PWMDisable;
uint32_t BuzzerPWMEnable = PWMDisable;
uint32_t ResolutionRatioType = RESRATIOTYPE0;  //for 16M SDRAM
uint32_t SystemOption = 0;  //for 16M SDRAM

uint8_t DisplayContrast = 0;
uint8_t DisplaySaturation = 0;
uint8_t DisplayBrightness = 0;

void set(uint32_t addr, uint32_t value) {
    volatile uint32_t * ptr = (volatile uint32_t *)(addr);
    *ptr = value;
}
//void Uint32ToUchar(uint32_t* pint, uint32_t len, char* pchar)
//{
//    uint32_t i = 0;
//    uint32_t j = 0;
//    uint32_t value = 0;
//    char* ptemp = NULL;
//    uint8_t temp = 0;
//    
//    if((pint == NULL) || (pchar == NULL))
//        return;
//    
//    for(i = 0; i < len; i++)
//    {
//        value = pint[i];
//        
//        ptemp = pchar + 7;
//        
//        for(j = 0; j < 8; j++)
//        {
//            temp = value % 16;
//            if(temp < 10)
//                temp += '0';
//            else
//                temp += 55;
//            
//            *(ptemp--) = temp;
//            
//            value >>= 4;
//        }
//        
//        pchar += 8;
//    }
//}

extern const char CPU1Version[32];
void SetProductInfo()
{
    TagPtr[SYSTEM_DEVICEID_TAG].setString((char *)(ConfigData.DeviceID), 0);

    /* Send share memory frame after rtos vTaskStartScheduler. */
    //ShareMemory_ReadCPU0StringInfoFrame(CPU0StringInfoSoftVersion, 64, 1, 0, ReadCPU0StringInfoResponseCB);

    setStrTagValue(SYSTEM_CPU1APPVERSION_TAG, (char*)CPU1Version);
    setStrTagValue(SYSTEM_CPU1BOOTVERSION_TAG, (char *)CPU1Version);
}

void SetResolutionRatioType(uint32_t type)
{
    if(type < RESRATIOTYPEEND)
        ResolutionRatioType = type;
}

TIM_HandleTypeDef hBLPwmTim = {.Instance = TIM3};
TIM_HandleTypeDef *htimBackLight = &hBLPwmTim;
uint32_t backLightChannel = TIM_CHANNEL_4;
uint32_t backLightPortAFx = GPIO_AF4;
#define BLTIMEROFF  HAL_TIM_PWM_Stop(&hBLPwmTim, backLightChannel);
#define BLTIMERON   HAL_TIM_PWM_Start(&hBLPwmTim, backLightChannel);

TIM_HandleTypeDef hBuzzerPwmTim = {.Instance = TIM0};
TIM_HandleTypeDef *htim_BUZZER = &hBuzzerPwmTim;
uint32_t BUZZERChannel = TIM_CHANNEL_1;
uint32_t BuzzerPortAFx = GPIO_AF4;
#define BUZZERTIMEROFF  HAL_TIM_PWM_Stop(&hBuzzerPwmTim, BUZZERChannel);
#define BUZZERTIMERON   HAL_TIM_PWM_Start(&hBuzzerPwmTim, BUZZERChannel);

void SetBacklightPWMEnable(uint32_t state)
{
    if(state == PWMEnable)
        BacklightPWMEnable = PWMEnable;
    else
        BacklightPWMEnable = PWMDisable;
}

void Backlight_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Pin = BACKLIGHT_GPIOPin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Alternate = backLightPortAFx;
    HAL_GPIO_Init(BACKLIGHT_GPIOX, &GPIO_InitStruct);
}

void Buzzer_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Pin = BUZZER_GPIOPin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Alternate = BuzzerPortAFx;
    HAL_GPIO_Init(BUZZER_GPIOX, &GPIO_InitStruct);
}

void SetBacklightBrightness(uint32_t brightness)
{
    uint32_t timer, channel, AFx;
    TIM_TypeDef* TIMx;

    if(brightness > 100)
        return;

    if(BacklightCurrentBrightness == brightness)
        return;

    BacklightCurrentBrightness = brightness;

    if(BacklightPWMEnable == PWMEnable)
    {
        CFG_pCfg2PWMTimerChannelAFX(BACKLIGHT_GPIOX, BACKLIGHT_GPIOPin, &TIMx, &channel, &AFx);
        hBLPwmTim.Instance = TIMx;
        backLightChannel = channel;
        backLightPortAFx = AFx;

        htimBackLight->Init.Prescaler = HAL_RCC_GetAPBClock()/(BacklightPWMFrequence*100) - 1;
        htimBackLight->Init.CounterMode = TIM_COUNTERMODE_UP;
        htimBackLight->Init.Period = 100 - 1;
        htimBackLight->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
        htimBackLight->Init.RepetitionCounter = 0;
        htimBackLight->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

        HAL_TIM_RegisterCallback(htimBackLight, HAL_TIM_PWM_MSPINIT_CB_ID, Backlight_TIM_PWM_MspInit);
        HAL_TIM_PWM_Init(htimBackLight);

        TIM_OC_InitTypeDef sConfigOC = {0};
        sConfigOC.OCMode = TIM_OCMODE_PWM1;
        sConfigOC.Pulse = BacklightCurrentBrightness;
        sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
        sConfigOC.OCNPolarity = TIM_OCNPOLARITY_LOW;
        sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
        sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
        sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
        HAL_TIM_PWM_ConfigChannel(htimBackLight, &sConfigOC, backLightChannel);

        BLTIMEROFF
    }
    else if(BacklightPWMEnable == PWMDisable)
    {
        GPIO_InitTypeDef Backlight_InitStruct;

        /* Config BL GPIO */
        HAL_GPIO_StructInit(&Backlight_InitStruct);
        Backlight_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
        Backlight_InitStruct.Pull = GPIO_PULLUP;
        Backlight_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        Backlight_InitStruct.Pin = BACKLIGHT_GPIOPin;
        HAL_GPIO_Init(BACKLIGHT_GPIOX, &Backlight_InitStruct);

        HAL_GPIO_WritePin(BACKLIGHT_GPIOX, BACKLIGHT_GPIOPin, GPIO_PIN_RESET);
    }
}

uint32_t CheckBacklight(void)//return 1 -> need StartBacklight; return 0 -> need not StartBacklight;
{
    if(BacklightPWMEnable == PWMEnable)
    {
        if(BacklightCurrentBrightness != 0)
        {
            if(HAL_TIM_GetChannelState(htimBackLight, backLightChannel) == HAL_TIM_CHANNEL_STATE_BUSY)
            {
                return 0;
            }
            else
            {
                return 1;
            }
        }
        else
        {
            return 0;
        }
        
    }
    else if(BacklightPWMEnable == PWMDisable)
    {
        if(BacklightCurrentBrightness != 0)
        {
			if(HAL_GPIO_ReadPin(BACKLIGHT_GPIOX, BACKLIGHT_GPIOPin)==0)
			{
				return 1;
			}
			else
			{
				return 0;
			}
		}
    }
	return 0;
}

extern uint8_t displayconuter;
uint8_t GetDisplayCounter(void)
{
	return displayconuter;
}

void StartBacklightForFivePoint(void)
{
    //return;
    static uint8_t fp_init_cpu1_abpart_flag = 0;

    if(BacklightPWMEnable == PWMEnable)
    {
        if(BacklightCurrentBrightness != 0)
        {
            BLTIMERON;
        }
        else
        {
            BLTIMEROFF;
        }

    }
    else if(BacklightPWMEnable == PWMDisable)
    {
        if(BacklightCurrentBrightness != 0)
        {
            HAL_GPIO_WritePin(BACKLIGHT_GPIOX, BACKLIGHT_GPIOPin, GPIO_PIN_SET);
        }
        else
        {
            HAL_GPIO_WritePin(BACKLIGHT_GPIOX, BACKLIGHT_GPIOPin, GPIO_PIN_RESET);
        }
    }

#if defined(USE_AB_DRIVER)
    if(0 == fp_init_cpu1_abpart_flag)
    {
        fp_init_cpu1_abpart_flag = 1;
        initCpu1ABpart();
    }
#endif
}

void StartBacklight(void)
{
    //return;
    static uint8_t init_cpu1_abpart_flag = 0;

    if(GetDisplayCounter() <= BACKLIGHTONFRAMENUMBER)
        return;

    if(BacklightPWMEnable == PWMEnable)
    {
        if(BacklightCurrentBrightness != 0)
        {
            BLTIMERON;
        }
        else
        {
            BLTIMEROFF;
        }
    }
    else if(BacklightPWMEnable == PWMDisable)
    {
        if(BacklightCurrentBrightness != 0)
        {
            HAL_GPIO_WritePin(BACKLIGHT_GPIOX, BACKLIGHT_GPIOPin, GPIO_PIN_SET);
        }
        else
        {
            HAL_GPIO_WritePin(BACKLIGHT_GPIOX, BACKLIGHT_GPIOPin, GPIO_PIN_RESET);
        }
    }

#if defined(USE_AB_DRIVER)
    if(0 == init_cpu1_abpart_flag)
    {
        init_cpu1_abpart_flag = 1;
        initCpu1TexABpart();
    }
#endif
}

void StopBacklight(void)
{
    if(BacklightPWMEnable == PWMEnable)
    {
        BLTIMEROFF;
    }
    else if(BacklightPWMEnable == PWMDisable)
    {
        HAL_GPIO_WritePin(BACKLIGHT_GPIOX, BACKLIGHT_GPIOPin, GPIO_PIN_RESET);
    }
}

void SetBacklightPWMFrequence(uint32_t frequence)
{
    if((HAL_RCC_GetAPBClock() / frequence) > BACKLIGHTPWMCOUNTERMAXVALUE)
        BacklightPWMFrequence = BACKLIGHTPWMFRE;
    else
        BacklightPWMFrequence = frequence;
}

void SetBacklightWait(uint32_t wait)
{
    if(BacklightPWMEnable == PWMEnable)
    {
        BacklightWaitOn = wait;
    }
    else
    {
        BacklightWaitOn = 0;
    }
}

void SetBacklightNormalBrightness(uint32_t brightness)
{
    BacklightNormalBrightness = brightness;
}

void SetBacklightWaitBrightness(uint32_t brightness)
{
    BacklightWaitBrightness = brightness;
}

void SetBacklightWaitDuration(uint32_t duration)
{
    BacklightWaitDuration = duration;
}

void SetBuzzerFrequence(uint32_t frequence)
{
    BuzzerFrequence = frequence;
}

void SetBuzzerDuty(uint32_t duty)
{
    BuzzerDuty = duty;
}

void SetBuzzerDutyDiv(uint32_t dutyDiv)
{
    BuzzerDutyDiv = dutyDiv;
}

void SetBuzzerDuration(uint32_t duration)
{
    BuzzerDuration = duration;
}

void SetBuzzerPWMEnable(uint32_t state)
{
    if(state == PWMEnable)
        BuzzerPWMEnable = PWMEnable;
    else
        BuzzerPWMEnable = PWMDisable;
}

void InitBuzzer(uint32_t frequence, uint32_t duty, uint32_t dutyDiv, uint32_t duration)
{
    uint32_t timer, channel, AFx;
    TIM_TypeDef* TIMx;

    if(BuzzerPWMEnable == PWMEnable)
    {
        CFG_pCfg2PWMTimerChannelAFX(BUZZER_GPIOX, BUZZER_GPIOPin, &TIMx, &channel, &AFx);
        hBuzzerPwmTim.Instance = TIMx;
        BUZZERChannel = channel;
        BuzzerPortAFx = AFx;

        htim_BUZZER->Init.Prescaler = HAL_RCC_GetAPBClock()/(BuzzerFrequence*100) - 1;
        htim_BUZZER->Init.CounterMode = TIM_COUNTERMODE_UP;
        htim_BUZZER->Init.Period = 100 - 1;
        htim_BUZZER->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
        htim_BUZZER->Init.RepetitionCounter = 0;
        htim_BUZZER->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
        HAL_TIM_RegisterCallback(htim_BUZZER, HAL_TIM_PWM_MSPINIT_CB_ID, Buzzer_TIM_PWM_MspInit);
        HAL_TIM_PWM_Init(htim_BUZZER);

        TIM_OC_InitTypeDef sConfigOC = {0};
        sConfigOC.OCMode = TIM_OCMODE_PWM1;
        sConfigOC.Pulse = 50;
        sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
        sConfigOC.OCNPolarity = TIM_OCNPOLARITY_LOW;
        sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
        sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
        sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
        HAL_TIM_PWM_ConfigChannel(htim_BUZZER, &sConfigOC, BUZZERChannel);


        HAL_TIM_Base_Stop(htim_BUZZER);
    }
    else if(BuzzerPWMEnable == PWMDisable)
    {
        GPIO_InitTypeDef BUZZER_InitStruct;

        /* Config BUZZER GPIO */
        HAL_GPIO_StructInit(&BUZZER_InitStruct);
        BUZZER_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
        BUZZER_InitStruct.Pull = GPIO_PULLUP;
        BUZZER_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        BUZZER_InitStruct.Pin = BUZZER_GPIOPin;
        HAL_GPIO_Init(BUZZER_GPIOX, &BUZZER_InitStruct);

        HAL_GPIO_WritePin(BUZZER_GPIOX, BUZZER_GPIOPin, GPIO_PIN_RESET);
    }
}

uint32_t CheckBuzzer(void)//return 1 -> need StopBuzzer; return 0 -> need not StopBuzzer;
{
    if(TouchSound > 0)
    {
        if(BuzzerPWMEnable == PWMEnable)
        {
            if(HAL_TIM_GetChannelState(htim_BUZZER, BUZZERChannel) == HAL_TIM_CHANNEL_STATE_BUSY)
            {
                return 1;
            }
            else
            {
                return 0;
            }
        }
        else if(BuzzerPWMEnable == PWMDisable)
        {
            if(HAL_GPIO_ReadPin(BUZZER_GPIOX, BUZZER_GPIOPin))
            {
                return 1;
            }
            else
            {
                return 0;
            }
        }
    }
    return 0;
}

void StartBuzzer(void)
{
    if(BuzzerPWMEnable == PWMEnable)
    {
        BUZZERTIMERON;
    }
    else if(BuzzerPWMEnable == PWMDisable)
    {
		if(BacklightCurrentBrightness != 0)
        {
            HAL_GPIO_WritePin(BUZZER_GPIOX, BUZZER_GPIOPin, GPIO_PIN_SET);
        }
        else
        {
            HAL_GPIO_WritePin(BUZZER_GPIOX, BUZZER_GPIOPin, GPIO_PIN_RESET);
        }
    }
	BuzzerStatus = 1;
}

void StopBuzzer(void)
{
    if(BuzzerPWMEnable == PWMEnable)
    {
        BUZZERTIMEROFF;
    }
    else if(BuzzerPWMEnable == PWMDisable)
    {
        HAL_GPIO_WritePin(BUZZER_GPIOX, BUZZER_GPIOPin, GPIO_PIN_RESET);
    }
    BuzzerStatus = 0;
}

void SetTouchSoundFlag(uint32_t flag)
{
    TouchSound = flag;
}

extern uint32_t ADC_DelayTimer;
void SetTRADCDelayTime(uint32_t time)
{
    ADC_DelayTimer = time;
}

void InitBacklightAndTimer(void)
{ 
    if((BacklightWaitOn > 0) && (BacklightPWMEnable == PWMEnable))
    {
        if(BacklightCurrentBrightness != BacklightNormalBrightness)
        {
            SetBacklightBrightness(BacklightNormalBrightness);
            StartBacklight();
        }
		
        hTimer0.mStopValue  = BacklightWaitDuration;
        InitAHMITimer(&hTimer0);
        StartAHMITimer(&hTimer0);
    }
}

void StartBuzzerAndTimer(void)
{
    if(TouchSound > 0)
    {
        StartBuzzer();
    
        hTimer1.mStopValue = BuzzerDuration;
        InitAHMITimer(&hTimer1);
        StartAHMITimer(&hTimer1);
    }
}

void StartBuzzerWithDuration(uint32_t duration)
{
    if(TouchSound > 0)
    {
        StartBuzzer();
    
        hTimer1.mStopValue = duration;
        InitAHMITimer(&hTimer1);
        StartAHMITimer(&hTimer1);
    }
}
       
void SetAHMIOutputRotation(uint32_t rotation)
{
    if(rotation == 0)
    {
         AHMIOutputRotation = DEGREE0;
    }
    else if(rotation == 90)
    {
         AHMIOutputRotation = DEGREE90;
    }
    else if(rotation == 180)
    {
         AHMIOutputRotation = DEGREE180;
    }
    else if(rotation == 270)
    {
         AHMIOutputRotation = DEGREE270;
    }
    else
    {
         AHMIOutputRotation = DEGREE0;
    }
}

void SetSystemOption(uint32_t option)
{
    if(option == 1)
    {
        SystemOption = 1;
    }
    else
    {
        SystemOption = 0;
    }
}

uint32_t GetAHMIOutputRotation(void)
{ 
    return AHMIOutputRotation;
}

void GetTouchScreenCalibrationFlag(uint32_t* PFlag, uint8_t *touchPar)
{
    if((*(uint32_t *)(touchPar) == TOUCHCALIFLAG) && ((TouchScreenType > TOUCHSCREENOFF) && (TouchScreenType < TOUCHSCREENCAPACITIVE)))
    {
        *PFlag = 0;

        csi_hal_interal_flash_sector_erase(BANK_WRITE_START_ADDR_FOR_TOUCH);
    }
}

static CODEC_HandleTypeDef haudio = {.Instance = CODEC};
static uint8_t haudioInitFlag = 0;
void SetVolume(uint32_t volume)
{
    if(volume > 100) return ;
    /* 只在首次调用时完成整块CODEC初始化上电，
           避免播放中反复调音量导致模拟前端反复上电、电源跌落影响TF卡读取 */
    if(haudioInitFlag == 0)
    {
       HAL_CODEC_StructInit(&haudio);
       HAL_CODEC_Init(&haudio);
       haudioInitFlag = 1;
    }
    HAL_CODEC_SetVolume(&haudio, volume);
}

uint32_t initAHMIHardware( void )
{
#ifdef EMBEDDED
    /* Default value */
    uint32_t para[DisplayParaNumber] = {0,   //polarity
#if defined(RGB888_SCREEN)
                                        800, 480, 20, 10, 210, 22, 46, 23, 100, 3, 1, 0,  //diaplay
                                        //1280, 480, 8, 4, 16, 8, 10, 10, 14, 4, 2, 0,  //diaplay
#elif defined(LVDS_SINGLE_SCREEN_DOUBLE_CHANNEL)
                                        1920, 720, 12, 4, 16, 20, 26, 8, 80, 3, 0, 0,  //diaplay
#elif defined(LVDS_SINGLE_SCREEN_SINGLE_CHANNEL) || defined(LVDS_DOUBLE_SCREEN_SINGLE_CHANNEL)
                                        1280, 800, 33, 2, 100, 20, 100, 30, 80, 3, 0, 0,  //diaplay
                                        //1280, 480, 108, 10, 100, 16, 200, 20, 80, 3, 0, 0,  //diaplay
                                        //1366, 768, 8, 4, 16, 8, 10, 10, 80, 3, 0, 0,  //diaplay
#endif
                                        0,  //ResolutionType
                                        1,  //crc
                                        1, 5000, 0, 100, 50, 6000,  // BackLight
                                        0, 4000, 300, 3000, 10,     //Buzzer
                                        0, 0, 0, 0,         //TouchScreen
                                        0,                  //System option
                                        100, 100, 100,      //display contrast, brightness, saturation
                                        1000                //ADC delay time
#if defined(CHIP_GC9005)
#if defined(RGB888_SCREEN)
                                        ,DISPALY_OUTMODE_RGB888,  //display output mode
#elif defined(LVDS_SINGLE_SCREEN_SINGLE_CHANNEL)
                                        ,DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_SINGLE_CHANNEL,  //display output mode
#elif defined(LVDS_SINGLE_SCREEN_DOUBLE_CHANNEL)
                                        ,DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_DOUBLE_CHANNEL,  //display output mode
#elif defined(LVDS_DOUBLE_SCREEN_SINGLE_CHANNEL)
                                        ,DISPALY_OUTMODE_LVDS_DOUBLE_SCREEN_SINGLE_CHANNEL,  //display output mode
#endif
                                        0,   //disable display channel1
                                        0,
                                        800, 480, 20, 10, 210, 22, 46, 23,  //diaplay
                                        4
#endif
                                        };
	uint32_t initAHMIHardwareState = AHMI_FUNC_SUCCESS;
	uint32_t UpgradeProductParaState;

#if defined(CHIP_GC9005)
	DISPLAY_BinConfPar cfg;
	DISPLAY_BinConfPar ch1cfg;
	uint8_t paraTemp[4096] = {0};
#endif
	
    /* init extern texture flash */
	TouchDebug_HardwareStage("I0 before flash");
	csi_hal_internal_flash_init();
	TouchDebug_HardwareStage("I1 flash ready");

    csi_hal_internal_flash_read((uint32_t)CFG_START_ADDR, 2048, paraTemp);
    CFG_vInit_ByDynamicAddr(paraTemp);
    CFG_vGetPinAndPortInfo();
    TouchDebug_HardwareStage("I2 CFG ready");

#if defined(CHIP_GC9005)
	csi_hal_internal_flash_read(BANK_WRITE_START_ADDR_PRODUCT_PARA, 2048, paraTemp);
	csi_hal_internal_flash_read(BANK_WRITE_START_ADDR_PRODUCT_PARA + 2048, 2048, paraTemp + 2048);

	/* Get data from procduct.bin */
	UpgradeProductParaState = UpgradeProductPara((uint32_t)paraTemp, para);
	if(UpgradeProductParaState == (EM_enErrRetModularInit | EM_ErrRetInit_GetProductDataErr))
	{
	    initAHMIHardwareState = (EM_enErrRetModularInit | EM_ErrRetInit_GetProductDataErr);
	}

	csi_hal_internal_flash_read(BANK_WRITE_START_ADDR_HWCONFIG, 2048, paraTemp);
	csi_hal_internal_flash_read(BANK_WRITE_START_ADDR_HWCONFIG + 2048, 2048, paraTemp + 2048);
	UpgradeProductParaState = UpgradeProductPara((uint32_t)paraTemp, para);
	if(UpgradeProductParaState == (EM_enErrRetModularInit | EM_ErrRetInit_GetProductDataErr))
	{
	    initAHMIHardwareState = (EM_enErrRetModularInit | EM_ErrRetInit_GetProductDataErr);
	}
#elif
	/* Get data from procduct.bin */
    UpgradeProductParaState = UpgradeProductPara(BANK_WRITE_START_ADDR_PRODUCT_PARA, para);
	if(UpgradeProductParaState == (EM_enErrRetModularInit | EM_ErrRetInit_GetProductDataErr))
	{
		initAHMIHardwareState = (EM_enErrRetModularInit | EM_ErrRetInit_GetProductDataErr);
	}
    UpgradeProductParaState = UpgradeProductPara(BANK_WRITE_START_ADDR_HWCONFIG, para);
	if(UpgradeProductParaState == (EM_enErrRetModularInit | EM_ErrRetInit_GetProductDataErr))
	{
		initAHMIHardwareState = (EM_enErrRetModularInit | EM_ErrRetInit_GetProductDataErr);
	}
#endif

#if defined(CHIP_GC9005)
	cfg.Hpixels = para[BINHPIXEL_VALUE];
	cfg.VLines = para[BINVLINES_VALUE];
	cfg.HSyncPW = para[BINHSYNCPW_VALUE];
	cfg.VSyncPW = para[BINVSYNCPW_VALUE];
	cfg.HFnPrch = para[BINHFNPRCH_VALUE];
	cfg.VFnPrch = para[BINVFNPRCH_VALUE];
	cfg.HBkPrch = para[BINHBKPRCH_VALUE];
	cfg.VBkPrch = para[BINVBKPRCH_VALUE];

	ch1cfg.Hpixels = para[BINCH2_HPIXEL_VALUE];
	ch1cfg.VLines = para[BINCH2_VLINES_VALUE];
	ch1cfg.HSyncPW = para[BINCH2_HSYNCPW_VALUE];
	ch1cfg.VSyncPW = para[BINCH2_VSYNCPW_VALUE];
	ch1cfg.HFnPrch = para[BINCH2_HFNPRCH_VALUE];
	ch1cfg.VFnPrch = para[BINCH2_VFNPRCH_VALUE];
	ch1cfg.HBkPrch = para[BINCH2_HBKPRCH_VALUE];
	ch1cfg.VBkPrch = para[BINCH2_VBKPRCH_VALUE];

	/* Initial Display & parameters by product.bin */
    TouchDebug_HardwareStage("I3 before display");
    InitDisplayByBin(
		para[BINPOLARITY],
		&cfg,
		para[BINOUTPUT_MODE],
//		para[BINCH2_DISPLAY_ENABELE],
		para[BINCH2_POLARITY],
		&ch1cfg,
        para[BINVCOMUTIPLY],
        para[BINCLKINDEVIDE],
        para[BINPLLOUTPUTDIVIDE],
        para[BINDISPLAY_DISPPRESCALER],
        FRAME_BASE_ADDR,
        FRAME_BASE_ADDR1);

#elif
    /* Initial Display & parameters by product.bin */
    InitDisplayByBin(
        para[BINPOLARITY],
        para[BINHPIXEL_VALUE],
        para[BINVLINES_VALUE],
        para[BINHSYNCPW_VALUE],
        para[BINVSYNCPW_VALUE],
        para[BINHFNPRCH_VALUE],
        para[BINVFNPRCH_VALUE],
        para[BINHBKPRCH_VALUE],
        para[BINVBKPRCH_VALUE],
        para[BINVCOMUTIPLY],
        para[BINCLKINDEVIDE],
        para[BINPLLOUTPUTDIVIDE],
        FRAME_BASE_ADDR);
#endif
    
    TouchDebug_HardwareStage("I4 display ready");
    SetAHMIOutputRotation(para[BINDISPLAYROTATE]);

    SetBacklightPWMEnable(para[BINBACKLIGHTPWMENABLE]);
    SetBacklightPWMFrequence(para[BINBACKLIGHTPWMFREQUENCE]);
    SetBacklightWait(para[BINBACKLIGHTON]);
    SetBacklightNormalBrightness(para[BINBACKLIGHTNORMAL]);
    SetBacklightWaitBrightness(para[BINBACKLIGHTWAIT]);
    SetBacklightWaitDuration(para[BINBACKLIGHTDURATION]);
    
    SetTouchSoundFlag(para[BINTOUCHSOUND]);
    SetBuzzerPWMEnable(para[BINBUZZERPWMENABLE]);
    SetBuzzerFrequence(para[BINBUZZERFREQUENCE]);
    SetBuzzerDuty(para[BINBUZZERDUTY]);
    SetBuzzerDutyDiv(para[BINBUZZERDUTYDIV]);
    SetBuzzerDuration(para[BINBINBUZZERDURATION]);
    SetTouchScreenType(para[BINTOUCHSCREENTYPE]);
    SetTouchScreenInterchangeXY(para[BINTOUCHSCREENCHANGEXY]);
    SetTouchScreenRotation(para[BINTOUCHSCREENROTATE]);
    SetResolutionRatioType(para[BINRESOLUTIONRATIOTYPE]);
    SetSystemOption(para[BINSYSTEMOPTION]);
    SetDisplayContrast(para[BINDISPLAYCONTRAST]);
	DisplayContrast = para[BINDISPLAYCONTRAST];
    SetDisplayBrightness(para[BINDISPLAYBRIGHTNESS]);
	DisplayBrightness = para[BINDISPLAYBRIGHTNESS];
    SetDisplaySaturation(para[BINDISPLAYSATURATION]);
	DisplaySaturation = para[BINDISPLAYSATURATION];
    SetTRADCDelayTime(para[BINTRADCDELAY]);
    TouchDebug_HardwareStage("I5 before backlight");
    
    if(BacklightWaitOn > 0)
    {
        SetBacklightBrightness(BacklightNormalBrightness);
        hTimer0.mStopValue  = BacklightWaitDuration;
        InitAHMITimer(&hTimer0);
        StartAHMITimer(&hTimer0);
    }
    else
    {
        SetBacklightBrightness(BacklightNormalBrightness);
    }
    
    TouchDebug_HardwareStage("I6 backlight ready");
    if(TouchSound > 0)
    {
        InitBuzzer(BuzzerFrequence, BuzzerDuty, BuzzerDutyDiv, BuzzerDuration);
    }
    TouchDebug_HardwareStage("I7 buzzer ready");
	
    #if 0
    uint32_t paraCounter = 0;
    uint32_t Bsourcebuffer[6] = {0x80000130, 0x00000000, 0x00000000, 0x032001E0, 0xffbfbfbf, 0x0e180000};
    /* 0x00004000, 0x0017b000, 0x002f2000, 0x00469000, 0x005e0000, 0x00757000, 0x008ce000, 0x00a45000, 0x00bbc000, 0x00d33000*/
    uint32_t Psourcebuffer[6] = {0x80008050, 0x00000000, 0x00000000, 0x032001E0, 0x00004000, 0x0e180000};
    uint32_t *ptr = (uint32_t*)0x2020C000;
    memset((uint32_t*)0x20300000, 0, 800*480*4);

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    AHMI_Config();
    AHMI_SetRot(AHMIOutputRotation);
    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Bsourcebuffer[0] = 0x800001e0;
    Bsourcebuffer[4] = 0x80300000;
    Psourcebuffer[4] = 0x0017b000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Psourcebuffer[4] = 0x002f2000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Psourcebuffer[4] = 0x00469000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Psourcebuffer[4] = 0x005e0000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Psourcebuffer[4] = 0x00757000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Psourcebuffer[4] = 0x008ce000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Psourcebuffer[4] = 0x00a45000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Psourcebuffer[4] = 0x00bbc000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    ptr = (uint32_t*)0x2020C000;
    Psourcebuffer[4] = 0x00d33000;

    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Bsourcebuffer[paraCounter];
        ptr++;
    }
    for(paraCounter=0;paraCounter<6;paraCounter++)
    {
        *ptr = Psourcebuffer[paraCounter];
        ptr++;
    }

    csi_hal_DCache_Flush();
    GPE_Cmd(ENABLE);
    for(paraCounter=0;paraCounter<100;paraCounter++);
    while((AHMI->STR & 0x1) == 0)
    {;}

    while(1);
    #endif

#if 0
    AHMIFS mAHMIFS, mAHMIFS1;
    SuperBlock mSuperBlock;
    int result = 0, num = 0;
    u8 data_test[16*1024] = {1,2,3,4,5,6,7,8,9,10};
    u8 dataread_test[16*1024] = {0};
    u8 gzipdata_test[16*1024] = {0x0,0xc0,0x51,0x0,0xee,0x9e,0x74,0xdd,0xd8,0xb3,0x28,0x0,0x36,0x32,0x36,0x39,0x66,0x32,
                                 0x34,0x61,0x65,0x36,0x62,0x64,0x63,0x61,0x35,0x33,0x66,0x38,0x30,0x31,0x32,0x66,0x31,0x62};

    mSuperBlock.magic = AHMIFS_MAGIC;
    mSuperBlock.sbOffset = SuperBlockStartAddr;
    mSuperBlock.blockSize = 128*1024;
    mSuperBlock.pageSize = 2*1024;
    mSuperBlock.blockNum = 10;
    mSuperBlock.partitions = 1;
    mSuperBlock.dataBlockNum = 1;
    mSuperBlock.dataStartAddr = SuperBlockStartAddr + mSuperBlock.blockSize;
    mSuperBlock.tempBlockNum = 1;
    mSuperBlock.partitionTable[0].partitionName = 'c';
    mSuperBlock.partitionTable[0].lookupTableAddr = SuperBlockStartAddr + 0x100;
    mSuperBlock.partitionTable[0].lookupTableBlocks = 2;
    mSuperBlock.partitionTable[0].indexAddr = SuperBlockStartAddr + 0x200;
    mSuperBlock.partitionTable[0].indexBlocks = 2;

    //result = -1;
    result = mAHMIFS.format(&mSuperBlock);
    //result = -1;
    result = mAHMIFS1.mount();
    //while(1)
    {
        //rt_enter_critical();
        //result = -1;
        result = mAHMIFS1.open("/c/abc.txt");

        //result = -1;
        result = mAHMIFS1.create("/c/abc.txt", 1, 16*1024);
        //result = -1;
        result = mAHMIFS1.write((u8)result, sizeof(gzipdata_test), (u32*)&num, gzipdata_test);
        mAHMIFS1.close(result);

        num = 0;
        //result = -1;
        result = mAHMIFS1.open("/c/abc.txt");
        //result = -1;
        if(num == 0)
        {
            result = mAHMIFS1.seek((u8)result, 4);
        }
        result = mAHMIFS1.read((u8)result, sizeof(dataread_test), (u32*)&num, dataread_test);
        //rt_exit_critical();
    }
    //while(1);
    #endif

    /* TOUCH SCREEN SUPPORT */
    if((TouchScreenType > TOUCHSCREENOFF) && (TouchScreenType < TOUCHSCREENTYPEEND))
    {
        /*  Configure touch screen and the chip */
        TouchDebug_HardwareStage("I8 before touch");
        AHMITouch_InitDevice();
        TouchDebug_HardwareStage("I9 touch ready");
        
        csi_hal_internal_flash_read(BANK_WRITE_START_ADDR_FOR_TOUCH, 2048, paraTemp);
        csi_hal_internal_flash_read(BANK_WRITE_START_ADDR_FOR_TOUCH + 2048, 2048, paraTemp + 2048);
        GetTouchScreenCalibrationFlag(&flag_Calibration, paraTemp);
		
		/*  Configure TIM1 for AHMITouch_vGetTouchInfo */
		//Timer1Init();
    }
	TouchDebug_HardwareStage("I10 touch config ready");
	
	return initAHMIHardwareState;
#endif
}

void DrawIndicateControlGPIOInit(void)
{
    GPIO_InitTypeDef Drawlight_InitStruct;

    if(DRAWLED_ENABLE)
    {
        /* Config BL GPIO */
        HAL_GPIO_StructInit(&Drawlight_InitStruct);
        Drawlight_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
        Drawlight_InitStruct.Pull = GPIO_PULLUP;
        Drawlight_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        Drawlight_InitStruct.Pin = DRAWLIGHT_GPIOPin;
        HAL_GPIO_Init(DRAWLIGHT_GPIOX, &Drawlight_InitStruct);

        HAL_GPIO_WritePin(DRAWLIGHT_GPIOX, DRAWLIGHT_GPIOPin, GPIO_PIN_RESET);
    }
}

extern "C" void DrawIndicateFlush(void)
{
    if(DRAWLED_ENABLE)
    {
        HAL_GPIO_TogglePin(DRAWLIGHT_GPIOX, DRAWLIGHT_GPIOPin);
    }
}

//-----------------------------
// function: HardwareInit
// @brief:
//-----------------------------
//#include "cm_backtrace.h"
extern const char CPU1Version[32];
void HardwareInit(void)
{
    SDRAM_IS_32MB =  1;

    //Prevent the DDR size used in the app from being inconsistent with the configuration in the bootloader
    DDR_Size_Verify();
    TouchDebug_HardwareStage("H0 DDR verified");

	/* Initial AHMIHardware */
    initAHMIHardware();
    TouchDebug_HardwareStage("H1 parameters ready");

//     GPIO_InitTypeDef bl_gpio = {0};

// HAL_GPIO_StructInit(&bl_gpio);
// bl_gpio.Mode  = GPIO_MODE_OUTPUT_PP;
// bl_gpio.Pull  = GPIO_PULLDOWN;
// bl_gpio.Speed = GPIO_SPEED_FREQ_HIGH;
// bl_gpio.Pin   = GPIO_PIN_10;

// /* 先预置输出寄存器为低，再切换为GPIO输出 */
// HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_RESET);
// HAL_GPIO_Init(GPIOC, &bl_gpio);
// HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_RESET);
// /* [DEBUG-BL4] 阻止后续任何代码重新配置PC10 */
// for (;;)
// {
//     HAL_GPIO_Init(GPIOC, &bl_gpio);
//     HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_RESET);
//     HAL_Delay(1000);

//     HAL_GPIO_Init(GPIOC, &bl_gpio);
//     HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_SET);
//     HAL_Delay(1000);
// }

//     StopBacklight();    // [DEBUG-BL1] 强制关闭CPU1配置的背光

    InitShMemTransportQueueStruct();
    TouchDebug_HardwareStage("H4 transport ready");
    InitCMDCommunicationStruct();
    TouchDebug_HardwareStage("H5 commands ready");
    HAL_SharedRAM_InterruptENABLE();
    TouchDebug_HardwareStage("H6 shared IRQ ready");

	/* Initial Timer */
	Timer0Init();
    TouchDebug_HardwareStage("H2 timer ready");

    DrawIndicateControlGPIOInit();
    TouchDebug_HardwareStage("H3 draw GPIO ready");

    screencast_init();
    TouchDebug_HardwareStage("H7 screencast ready");

	WDG_CPU1_Init();
    TouchDebug_HardwareStage("H8 watchdog ready");
}

extern uint32_t AHMITick;
uint32_t old_AHMITicks = 0;
uint8_t led_flag = 0;

#define     MAX_SENDVALUE_COUNT     20
SendValueType aSendValue[MAX_SENDVALUE_COUNT];
uint32_t offsetOfSendValue = 0;

void AddRegValueToArray(uint32_t regId)
{
    uint32_t tagID = 0;
    uint32_t value = 0;

    if (offsetOfSendValue >= MAX_SENDVALUE_COUNT)
    {
        return;
    }

    aSendValue[offsetOfSendValue].mID = regId;
    tagID = regID2TagID(aSendValue[offsetOfSendValue].mID);
    value = getTagValue(tagID);
    aSendValue[offsetOfSendValue].mValue = value;
    offsetOfSendValue++;
}

void SendRegValuePeriod(void)
{

    if((AHMITick - old_AHMITicks) > 1000)
    {
        offsetOfSendValue = 0;

        AddRegValueToArray(2);

        ShareMemory_SendDataFrame(0, offsetOfSendValue, aSendValue, 50, 0, 0);

        old_AHMITicks = AHMITick;
    }
}


void SetValueTask(void* pvParameters)
{
//	SendValueType Value;
    
    uint32_t i = 0;
	
	/* Set Version Information System String Tag. */
    SetProductInfo();
	
 	for(;;)
 	{   
//		//for breathing lamp
//		if((AHMITick - old_AHMITicks) > 1000)
//		{
//			led_flag = !led_flag;
//			Value.mID = 0;
//			Value.mValue = led_flag;
//			ShareMemory_SendDrawDoneFrame(0, 1, &Value, 50, 0, 0);
//			old_AHMITicks = AHMITick;
//		}
        
        
		if(i < 20)
        {
            TagPtr[SYSTEM_FRAME_RATE_TAG].setValue(AHMIDone_fps, SYSTEM_FRAME_RATE_TAG);
            i++;
        }
        
        /* Response poll function. */
        WaitForResponse();

        /* Receive data poll function. */
        ReceiveDataPoll();

        /* Send data poll function. */
        ShareMemoryPoll(&queueManage2);
        
        vTaskDelay(1 / portTICK_RATE_MS);
 	}
}

//void SetRTCTask(void* pvParameters)
//{
//    uint32_t date = 0;
//    uint32_t time = 0;
// 	for(;;)
// 	{   
//        
//        date = RTC_GetCurrentDate();
//        time = RTC_GetCurrentTime();
//        
//        setTagValue(SYSTEM_RTC_YEAR_TAG, date);
//        
//        setTagValue(SYSTEM_RTC_HOUR_MINUITE_TAG, time);
//        
//        vTaskDelay(5 / portTICK_RATE_MS);
// 	}
//}

extern "C" void My_TIM0_IRQHandler(void);
TIM_HandleTypeDef htim0;
void Timer0Init(void)
{
    TIM_TypeDef* timer = NULL;
    uint16_t irqn = 0;

    CFG_pCfg2Timer(CFG_Get_sys_ahmi_timer(), &timer, &irqn);

    //500us
    htim0.Instance = timer;
    htim0.Init.Prescaler = HAL_RCC_GetAPBClock()/10000 - 1;
    htim0.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim0.Init.Period = 5 - 1;
    htim0.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim0.Init.RepetitionCounter = 0;
    htim0.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
	
	HAL_TIM_Base_Init(&htim0);
	
    csi_hal_irq_register(irqn, (void *)My_TIM0_IRQHandler);
    csi_hal_irq_enable(irqn);

	HAL_TIM_Base_Start_IT(&htim0);
}

#if 0
TIM_HandleTypeDef htim1 = {.Instance = TIM1};
void Timer1Init(void)
{
    //5ms
    htim1.Init.Prescaler = HAL_RCC_GetAPBClock()/10000 - 1;
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 50 - 1;
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

	HAL_TIM_Base_Init(&htim1);

	csi_hal_irq_register(TIM1_IRQn, NULL);
	csi_hal_irq_enable(TIM1_IRQn);

	HAL_TIM_Base_Start_IT(&htim1);
}
#endif

void AHMITIMCB0(void)
{
	if(BacklightCurrentBrightness <= BacklightWaitBrightness)
	{
		SetBacklightBrightness(BacklightCurrentBrightness);
		StartBacklight();
	}
	else
	{
		SetBacklightBrightness(BacklightWaitBrightness);
		StartBacklight();
	}
}

void AHMITIMCB1(void)
{
    StopBuzzer();
}


