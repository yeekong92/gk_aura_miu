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
#include "alarm.h"
#include "logger.h"
#include "nfctag.h"
#include "pulsecntr.h"
#include "rtc.h"
#include "rtcwkup.h"
#include "msg.h"
#include "bc66link.h"

MGT_TaskInfo_t pMGT_TaskInfo[MAX_TaskId];

static bool bSwitchBankRequested= false;

static inline void MGT_JumpToProgram(uint32_t programStartAddress, uint32_t programLength, uint32_t programChecksum)
{
	uint32_t _calculatedChecksum;

	if((((uint32_t)&main)>= programStartAddress)&& (((uint32_t)&main)< (programStartAddress+ programLength)))
	{
		/*no need to jump*/
		DBG_Print("Staying in address %d.\r\n", programStartAddress);
		//__DIAG__(DCODE_STAY_ON_CURRENT_BANK);
	}
	else
	{
		_calculatedChecksum=  CFG_GetFWUChecksum(0x0000, (uint8_t *)programStartAddress, programLength);

	    /*jump if the CRC is valid*/
	    if(_calculatedChecksum== programChecksum)
	    {
			//__DIAG__(DCODE_JUMPING_TO_OTHER_BANK);

//	        uint32_t _msp = *((__IO uint32_t *)programStartAddress);/*first 4 bytes of the image will contain the new stack pointer.*/
//	        uint32_t _resetHandlerAddress= *(__IO uint32_t *)(programStartAddress + 4);/*offset by four to get past the stack pointer.*/
//	    	void (*Jump)(void)= (void*)_resetHandlerAddress;
//
//	        //SysTick->CTRL = 0;
//	        //SysTick->LOAD = 0;
//	        //SysTick->VAL = 0;
//
//	        //disable interupts
//	        //__set_PRIMASK(1);
//	        //__disable_irq();
//
//	    	/*1. Change ISR vector table location*/
//	    	__disable_irq();
//	         SCB->VTOR= programStartAddress;
//	    	__DSB();/*data synchronization barrier*/
//	    	__enable_irq();
//
//	    	/*2. Set the location of main stack pointer*/
//	        __set_MSP(_msp);
//
//	        /*3. Do the jump*/
//	        Jump();

			typedef void(*pMainApp)(void);
			pMainApp mainApplication;
			uint32_t mainAppAddr =  (uint32_t)programStartAddress;
			uint32_t mainAppStack = (uint32_t)*((uint32_t*)mainAppAddr);
			mainApplication = (pMainApp)*(uint32_t*)(mainAppAddr + 4); // Corrected!!!

			__disable_irq();
			__set_MSP(mainAppStack);
			SCB->VTOR = mainAppAddr;
			__enable_irq();

			mainApplication();
	    }
	}
}

void MGT_PreInit(void)
{
	if(SUCCESS== CFG_LoadSystem(&config))
	{
		//__DIAG__(DCODE_LOAD_SYS_CFG);
		MGT_JumpToProgram(config.system.programStartAddress, config.system.programLength, config.system.programChecksum);
    }

	/* MCU Configuration--------------------------------------------------------*/
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
	NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

	MGTPWR_InitGPIO();
	MGTPWR_InitPower();
	MGTPWR_InitStopMode();

	/* Configure the system clock */
	MGTCLK_InitSystemClock(config.system.mcuFrequency);

	/* Configure 1ms systick */
	HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq()/1000);
	//__DIAG__(DCODE_PREINIT_DONE);
}

void MGT_Init(void)
{
	RTCWKUP_Init();
}

void MGT_Task(void)
{
	/*Extra awake cycle is needed because KeepAwake and Task are called independently.
	 * KeepAwake might already approved sleep condition but Task might just finish sleep inhibited job and switching to next job.
	 * We want to give the Task to check for next job before we sleep.*/

	static uint8_t _extraCycle= MGT_CFG_EXTRA_AWAKE_CYCLE;

	if(
			(0== _extraCycle--)
			&&(SLEEP_TaskState== PULSECNTR_TaskState())
			&&(SLEEP_TaskState== NBIOT_TaskState())
			&&(SLEEP_TaskState== SENSOR_TaskState())
			&&(SLEEP_TaskState== ALARM_TaskState())
			&&(SLEEP_TaskState== LOGGER_TaskState())
			&&(SLEEP_TaskState== NFCTAG_TaskState())
			&&(SLEEP_TaskState== MSG_TaskState())
			&&(SLEEP_TaskState== DBG_TaskState())
		)
	{
		uint32_t _timestamp= MGT_GetTick();

		if(true== bSwitchBankRequested)
		{
			MGT_JumpToProgram(config.system.programStartAddress, config.system.programLength, config.system.programChecksum);
		}

		//MGTPWR_EnterStopMode2();
		if(NULL!= MGTCLK_InitWakeupClock)
		{
			MGTCLK_InitWakeupClock();
		}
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

bool MGT_IsAwake(MGT_TaskId_t _taskId)
{
	return RTCWKUP_IsAwake(_taskId);
}

void MGT_Sleep(MGT_TaskId_t _taskId, uint32_t _periodMs)
{
	RTCWKUP_Sleep(_taskId, _periodMs);
	//DBG_Print("%s Request sleep for %d ms. curr:%llu next:%llu\r\n", MGT_GetTaskIdName(_taskId), _periodMs, RTCWKUP_GetCurrRequest(), RTCWKUP_GetNextRequest());
}

bool MGT_IsTimeout(MGT_TaskId_t _taskId)
{
	return RTCWKUP_IsAwake(_taskId);
}

void MGT_SetTimeout(MGT_TaskId_t _taskId, uint32_t _periodMs)
{
	RTCWKUP_Sleep(_taskId, _periodMs);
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

const char* MGT_GetTaskIdName(MGT_TaskId_t _taskId)
{
	 switch(_taskId)
	 {
		 case NO_TASK_TaskId:
			 return "NoTask";
			 break;
		case M95M01_TaskId:
			 return "M95M01";
			 break;
		case BC66_PHY_TaskId:
			 return "BC66_Phy";
			 break;
		case BC66_LINK_TaskId:
			 return "BC66_Link";
			 break;
		case PULSE_CNTR_TaskId:
			 return "Pulse_Cntr";
			 break;
		case EXTI_TaskId:
			 return "Exti";
			 break;
		case METER_Log_TaskId:
			 return "Meter_Log";
			 break;
		case NBIOT_TaskId:
			 return "Nbiot";
			 break;
		case NBIOT_GKCOAP_TaskId:
			 return "Nbiot_GKCOAP";
			 break;
		case NBIOT_GKCOAP_REPORT_TaskId:
			 return "Nbiot_GKCOAP_REPORT";
			 break;
		case NFC_TaskId:
			 return "Nfc";
			 break;
		case RTC_TaskId:
			 return "Rtc";
			 break;
		case MSG_TaskId:
			 return "Msg";
			 break;
		case WMBUS_TaskId:
			 return "Wmbus";
			 break;
		case DBG_TaskId:
			 return "Dbg";
			 break;
		case SENSOR_TaskId:
			 return "Sensor";
			 break;
		case FLOWSENSOR_TaskId:
			 return "FlowSensor";
			break;
		case MCUADC_TaskId:
			 return "McuAdc";
			 break;
		case DIAG_TaskId:
			return "Diag";
			break;
		case ALARM_TaskId:
			return "Alarm";
			break;
		case MAX_TaskId:
			 return "MAX";
			 break;
		default:
			 return "";
			 break;
	 }
}

void MGT_RequestReboot(bool _whatever)
{
	NVIC_SystemReset();
}

void MGT_RequestSwitchBank(void)
{
	bSwitchBankRequested= true;
}

void MGT_Request(MGT_MgtRequest_t _request)
{
	switch(_request)
	{
		case NONE_MgtRequest:
		case SOFT_REBOOT_MgtRequest:
		case HARD_REBOOT_MgtRequest:
		case SOFT_SHUTDOWN_MgtRequest:
		case HARD_SHUTDOWN_MgtRequest:
		case PVD_BOR_SHUTDOWN_MgtRequest:
		case SWITCH_BANK_MgtRequest:
			config.system.rteBootType= (MGT_Boot_t)_request;
			break;
		case ENABLE_STOP_MODE_MgtRequest:
			config.system.rteStopModeDisabled= false;
			break;
		case DISABLE_STOP_MODE_MgtRequest:
			config.system.rteStopModeDisabled= true;
			break;
	}
}

void MGT_FailureHandler(void)
{

}
