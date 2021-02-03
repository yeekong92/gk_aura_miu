/*
 * mgt.c
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "mgt.h"
#include "lptim2.h"
#include "sensor.h"
#include "bc66_link.h"
#include "logger.h"
#include "nfctag.h"
#include "pulsecntr.h"
#include "rtc.h"
#include "rtcwkup.h"

static void MGT_InitMCU(void);
static void MGT_InitStopMode(void);
static void MGT_InitGPIO(void);
static void MGT_InitPower(void);
static void MGT_ConfigSystemClock(void);
static void MGT_EnterStopMode2(void);

MGT_TaskInfoTypeDef pMGT_TaskInfo[MAX_TASKID];

static inline void MGT_JumpToProgram(uint32_t programStartAddress, uint32_t programLength, uint32_t programChecksum)
{
	uint32_t calculatedCRC;

	if((((uint32_t)&main)>= programStartAddress)&& (((uint32_t)&main)< (programStartAddress+ programLength)))
	{
		/*no need to jump*/
	}
	else
	{
		/*check if the CRC is valid*/
		LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_CRC);
		int i= programStartAddress;
		for(; i< (programLength/ 4); i+= 4)
		{
			LL_CRC_FeedData32(CRC, ((uint32_t*)i)[0]);
		}

		/* Last bytes specific handling */
		if(0!= (programLength% 4))
		{
			if(1== (programLength% 4))
			{
				LL_CRC_FeedData8(CRC, ((uint8_t*)i)[0]);
			}
			else if(2== (programLength% 4))
			{
				LL_CRC_FeedData16(CRC, ((uint16_t*)i)[0]);
			}
			else if(3== (programLength% 4))
			{
				LL_CRC_FeedData16(CRC, ((uint16_t*)i)[0]); i+= 2;
				LL_CRC_FeedData8(CRC,  ((uint8_t*)i)[0]);
			}
		}
		calculatedCRC= LL_CRC_ReadData32(CRC);
	    LL_AHB1_GRP1_DisableClock(LL_AHB1_GRP1_PERIPH_CRC);

	    /*jump if the CRC is valid*/
	    if(calculatedCRC== programChecksum)
	    {
	    	void *ptr = (void *)programStartAddress;
	    	goto *ptr;
	    }
	}
}

void MGT_PreInit(void)
{
	if(SUCCESS== CFG_LoadSystem(&config))
	{
		MGT_JumpToProgram(config.system.programStartAddress, config.system.programLength, config.system.programChecksum);
	}

	MGT_InitMCU();
	MGT_InitStopMode();
}

void MGT_Init(void)
{
	RTC_WKUP_Init();
}

static void MGT_InitMCU(void)
{
	/* MCU Configuration--------------------------------------------------------*/
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
	NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

	MGT_InitGPIO();
	MGT_InitPower();

	/* Configure the system clock */
	MGT_ConfigSystemClock();
}

static void MGT_InitGPIO(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Mode= LL_GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull= LL_GPIO_PULL_NO;

	/*except debug swdio(a13) and swclk(a14)*/
	GPIO_InitStruct.Pin= (	LL_GPIO_PIN_0| LL_GPIO_PIN_1| LL_GPIO_PIN_2| LL_GPIO_PIN_3| LL_GPIO_PIN_4|
							LL_GPIO_PIN_5| LL_GPIO_PIN_6| LL_GPIO_PIN_7| LL_GPIO_PIN_8| LL_GPIO_PIN_9|
							LL_GPIO_PIN_10|	LL_GPIO_PIN_11| LL_GPIO_PIN_12| LL_GPIO_PIN_15);
	GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
	LL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	/*except debug LSE pins. Port C only have 3 pins*/
	GPIO_InitStruct.Pin= LL_GPIO_PIN_13;
	//GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC);
	LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	GPIO_InitStruct.Pin= LL_GPIO_PIN_ALL;
	LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOH);
	LL_GPIO_Init(GPIOH, &GPIO_InitStruct);
}

static void MGT_InitPower(void)
{
	IOCTRL_MainPower_Init(true);

	IOCTRL_RadioPower_Init(false);
	//IOCTRL_RadioPowerBypass_Init(false);/*never set to 1 when RadioPower is off, cos the pin will suck current*/
	//IOCTRL_NFCPower_Init(false);
	//IOCTRL_SEOnOff_Init(false);
}

static void MGT_InitStopMode(void)
{
	LL_DBGMCU_DisableDBGStopMode();
	//LL_DBGMCU_APB1_GRP1_UnFreezePeriph(LL_DBGMCU_APB1_GRP1_LPTIM1_STOP);
	//LL_DBGMCU_EnableDBGStopMode();
	//LL_DBGMCU_APB1_GRP2_FreezePeriph(LL_DBGMCU_APB1_GRP2_LPTIM2_STOP);
	//LL_RCC_SetClkAfterWakeFromStop(LL_RCC_STOP_WAKEUPCLOCK_MSI);
}

static void MGT_EnterStopMode2(void)
{
    LL_PWR_SetPowerMode(LL_PWR_MODE_STOP2); /* Enter STOP 2 mode */
    LL_LPM_EnableDeepSleep();  /* Set SLEEPDEEP bit of Cortex System Control Register */
    __WFI();/* Request Wait For Interrupt */
}

static void MGT_ConfigSystemClock1(void)
{
  /* MSI configuration and activation */
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_4);
  LL_RCC_MSI_Enable();
  while(LL_RCC_MSI_IsReady() != 1)
  {
  };

  /* Main PLL configuration and activation */
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_MSI, LL_RCC_PLLM_DIV_1, 40, LL_RCC_PLLR_DIV_2);
  LL_RCC_PLL_Enable();
  LL_RCC_PLL_EnableDomain_SYS();
  while(LL_RCC_PLL_IsReady() != 1)
  {
  };

  /* Sysclk activation on the main PLL */
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {
  };

  /* Set APB1 & APB2 prescaler*/
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);

  /* Set systick to 1ms in using frequency set to 80MHz */
  /* This frequency can be calculated through LL RCC macro */
  /* ex: __LL_RCC_CALC_PLLCLK_FREQ(__LL_RCC_CALC_MSI_FREQ(LL_RCC_MSIRANGESEL_RUN, LL_RCC_MSIRANGE_6),
                                  LL_RCC_PLLM_DIV_1, 40, LL_RCC_PLLR_DIV_2)*/
  LL_Init1msTick(80000000);

  /* Update CMSIS variable (which can be updated also through SystemCoreClockUpdate function) */
  LL_SetSystemCoreClock(80000000);
}

static void MGT_ConfigSystemClock(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_0)
  {
  }
  //LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  LL_RCC_MSI_Enable();

   /* Wait till MSI is ready */
  while(LL_RCC_MSI_IsReady() != 1)
  {

  }
  LL_RCC_MSI_EnablePLLMode();
  LL_RCC_MSI_EnableRangeSelection();
  LL_RCC_MSI_SetRange(LL_RCC_MSIRANGE_6);
  LL_RCC_MSI_SetCalibTrimming(16);
  LL_PWR_EnableBkUpAccess();

//  LL_RCC_LSE_SetDriveCapability(LL_RCC_LSEDRIVE_LOW);
//  LL_RCC_LSE_Enable();
//
//  /* Wait till LSE is ready */
// while(LL_RCC_LSE_IsReady() != 1)
// {
//
// }
  if(0== LL_RCC_LSE_IsReady())
  {
    LL_RCC_ForceBackupDomainReset();
    LL_RCC_ReleaseBackupDomainReset();
    LL_RCC_LSE_SetDriveCapability(LL_RCC_LSEDRIVE_LOW);
    LL_RCC_LSE_Enable();
    while(1!= LL_RCC_LSE_IsReady())
    {
    }
    LL_RCC_SetRTCClockSource(LL_RCC_RTC_CLKSOURCE_LSE);

    /*##-3- Enable RTC peripheral Clocks #######################################*/
    /* Enable RTC Clock */
    LL_RCC_EnableRTC();
  }

  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_MSI);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_MSI)
  {

  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);

  LL_Init1msTick(4000000);

  LL_SetSystemCoreClock(4000000);
  LL_RCC_SetI2CClockSource(LL_RCC_I2C1_CLKSOURCE_PCLK1);
}

void MGT_Task(void)
{
	/*Extra awake cycle is needed because KeepAwake and Task are called independently.
	 * KeepAwake might already approved sleep condition but Task might just finish sleep inhibited job and switching to next job.
	 * We want to give the Task to check for next job before we sleep.*/

	static uint8_t _extraCycle= MGT_CFG_EXTRA_AWAKE_CYCLE;

	if(
			(0== _extraCycle--)
			&&(false== PULSECNTR_KeepAwake())
			&&(false== BC66_LINK_KeepAwake())
			&&(false== SENSOR_KeepAwake())
			&&(false== LOGGER_KeepAwake())
			&&(false== NFCTAG_KeepAwake())
			&&(false== MSG_KeepAwake())
			&&(false== DBG_KeepAwake())
		)
	{
		uint32_t _timestamp= MGT_GetTick();

		MGT_EnterStopMode2();
		_extraCycle= MGT_CFG_EXTRA_AWAKE_CYCLE;

		uint32_t _timestamp2= MGT_GetTick();
		uint32_t _timestamp3= _timestamp2-_timestamp;
		//DBG_Print("MGT Slept for: %d ms (%u - %u).\r\n", _timestamp3, _timestamp2, _timestamp);
	}
}

uint32_t MGT_GetTick()
{
	return RTC_GetTick_Milisecond();
}

bool MGT_IsAwake(MGT_TaskIDTypeDef _taskId)
{
	return RTC_WKUP_IsAwake(_taskId);
}

void MGT_Sleep(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs)
{
	//DBG_Print("%s Request sleep for %d ms.\r\n", MGT_GetTaskIdName(_taskId), _periodMs);
	RTC_WKUP_Sleep(_taskId, _periodMs);
}

bool MGT_IsTimeout(MGT_TaskIDTypeDef _taskId)
{
	return RTC_WKUP_IsAwake(_taskId);
}

void MGT_SetTimeout(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs)
{
	RTC_WKUP_Sleep(_taskId, _periodMs);
}

void MGT_Delay(uint32_t _periodMs)
{
	LL_mDelay(_periodMs);
}

void MGT_EnablePortClock(GPIO_TypeDef *_gpioPort)
{
	switch((uint32_t)_gpioPort)
	{
		case (uint32_t)GPIOA:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
			break;
		case (uint32_t)GPIOB:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
			break;
		case (uint32_t)GPIOC:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC);
			break;
		case (uint32_t)GPIOD:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOD);
			break;
		case (uint32_t)GPIOE:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOE);
			break;
		case (uint32_t)GPIOH:
			LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOH);
			break;
	}
}

const char* MGT_GetTaskIdName(MGT_TaskIDTypeDef _taskId)
{
	 switch(_taskId)
	 {
		 case NoTask_TaskId:
			 return "NoTask";
			 break;
		case M95M01_TaskId:
			 return "M95M01";
			 break;
		case BC66_Phy_TaskId:
			 return "BC66_Phy";
			 break;
		case BC66_Link_TaskId:
			 return "BC66_Link";
			 break;
		case Pulse_Cntr_TaskId:
			 return "Pulse_Cntr";
			 break;
		case Exti_TaskId:
			 return "Exti";
			 break;
		case Meter_Log_TaskId:
			 return "Meter_Log";
			 break;
		case Nbiot_TaskId:
			 return "Nbiot";
			 break;
		case Nbiot_MsgReply_SubTaskId:
			 return "Nbiot_MsgReply";
			 break;
		case Nfc_TaskId:
			 return "Nfc";
			 break;
		case Rtc_TaskId:
			 return "Rtc";
			 break;
		case Msg_TaskId:
			 return "Msg";
			 break;
		case Wmbus_TaskId:
			 return "Wmbus";
			 break;
		case Dbg_TaskId:
			 return "Dbg";
			 break;
		case Sensor_TaskId:
			 return "Sensor";
			 break;
		case McuAdc_TaskId:
			 return "McuAdc";
			 break;
		case MAX_TASKID:
			 return "MAX";
			 break;
		default:
			 return "";
			 break;
	 }
}

void MGT_FailureHandler(void)
{

}
