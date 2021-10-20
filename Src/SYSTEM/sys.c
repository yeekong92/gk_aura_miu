/*
 * sys.c
 *
 *  Created on: 18 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "sys.h"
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

SYS_TaskInfo_t pSYS_TaskInfo[MAX_TaskId];

static inline void SYS_JumpToProgram(uint32_t programStartAddress, uint32_t programLength, uint32_t programChecksum)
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

uint32_t SYS_GetTick()
{
	return RTC_GetTick_Milisecond();
}

bool SYS_IsAwake(SYS_TaskId_t _taskId)
{
	return RTCWKUP_IsAwake(_taskId);
}

void SYS_Sleep(SYS_TaskId_t _taskId, uint32_t _periodMs)
{
	RTCWKUP_Sleep(_taskId, _periodMs);
	//DBG_Print("%s Request sleep for %d ms. curr:%llu next:%llu\r\n", SYS_GetTaskIdName(_taskId), _periodMs, RTCWKUP_GetCurrRequest(), RTCWKUP_GetNextRequest());
}

bool SYS_IsTimeout(SYS_TaskId_t _taskId)
{
	return RTCWKUP_IsAwake(_taskId);
}

void SYS_SetTimeout(SYS_TaskId_t _taskId, uint32_t _periodMs)
{
	RTCWKUP_Sleep(_taskId, _periodMs);
}

void SYS_Delay(uint32_t _periodMs)
{
	LL_mDelay(_periodMs);
}

void SYS_EnablePortClock(GPIO_TypeDef *_gpioPort)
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

const char* SYS_GetTaskIdName(SYS_TaskId_t _taskId)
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

ErrorStatus SYS_SaveContext(void)
{

}

ErrorStatus SYS_SaveContext_Minimal(void)
{

}

void SYS_FailureHandler(void)
{

}

void SYS_FailureHandler_Critical(uint32_t _stack[])
{
//	  while (1)
//	  {
//		  MGT_HardFaultReboot(_stack[6]);/*pc at location 6*/
//	  }
}

void SYS_PVD_Init(bool _enable, uint32_t _pvdLevel)
{
	if(true== _enable)
	{
		LL_EXTI_InitTypeDef EXTI_InitStruct;

		LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
		LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

		EXTI_InitStruct.Line_0_31= LL_EXTI_LINE_16; /*PVD generate interrupt on this line*/
		EXTI_InitStruct.LineCommand= ENABLE;
		EXTI_InitStruct.Mode= LL_EXTI_MODE_IT;
		EXTI_InitStruct.Trigger= LL_EXTI_TRIGGER_RISING;/*rising will give interrupt when voltage is dropping*/
		LL_EXTI_Init(&EXTI_InitStruct);

		NVIC_SetPriority(PVD_PVM_IRQn, SYS_CFG_PVD_PRIORITY);
		NVIC_EnableIRQ(PVD_PVM_IRQn);

		LL_PWR_SetPVDLevel(_pvdLevel);
		LL_PWR_EnablePVD();
	}
	else
	{
		NVIC_DisableIRQ(PVD_PVM_IRQn);
		LL_PWR_DisablePVD();
	}
}

void SYS_BOR_Init(uint32_t _borLevel)
{
	FLASH_OBProgramInitTypeDef _config= {0};

	HAL_FLASHEx_OBGetConfig(&_config );

	if((FLASH_OPTR_BOR_LEV& _config.USERConfig)== _borLevel)
	{
		return;
	}

	if(ERROR== SYS_SaveContext_Minimal())
	{
		//return;/*no escape, must reboot*/
	}

	if(HAL_OK== HAL_FLASH_OB_Unlock())
	{
		_config.OptionType= OPTIONBYTE_USER;
		_config.USERType= OB_USER_BOR_LEV;
		_config.USERConfig= _borLevel;
		HAL_FLASHEx_OBProgram(&_config);
		//HAL_FLASH_OB_Lock();
		HAL_FLASH_OB_Launch();/*this will reset the mcu*/
	}
}

void SYS_Watchdog_Init(uint32_t _counter, uint32_t _prescaler)
{
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_WWDG);

	NVIC_SetPriority(WWDG_IRQn, SYS_CFG_WATCHDOG_PRIORITY);
	NVIC_EnableIRQ(WWDG_IRQn);

	LL_WWDG_SetCounter(WWDG, _counter);
	LL_WWDG_Enable(WWDG);
	LL_WWDG_SetPrescaler(WWDG, _prescaler);
	LL_WWDG_SetWindow(WWDG, _counter);
	LL_WWDG_EnableIT_EWKUP(WWDG);
}

void SYS_Watchdog_Clear(void)
{
	LL_WWDG_SetCounter(WWDG, 0x7E);
}

void SYS_PreInit(void)
{
	if(SUCCESS== CFG_LoadSystem(&config))
	{
		//__DIAG__(DCODE_LOAD_SYS_CFG);
		SYS_JumpToProgram(config.system.programStartAddress, config.system.programLength, config.system.programChecksum);
    }

	/* MCU Configuration--------------------------------------------------------*/
	LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
	NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

	SYSPWR_InitGPIO();
	SYSPWR_InitPower();
	SYSPWR_InitStopMode();

	/* Configure the system clock */
	SYSCLK_InitSystemClock(config.system.mcuFrequency);

	/* Configure the PVD, BOR and Watchdog */
	SYS_PVD_Init(config.system.PVDEnabled, config.system.PVDLevel);
	SYS_BOR_Init(config.system.BORLevel);
	SYS_Watchdog_Init((uint32_t)config.system.watchdogCounter, config.system.watchdogPrescaler);

	/* Configure 1ms systick */
	HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq()/1000);
	//__DIAG__(DCODE_PREINIT_DONE);
}

ErrorStatus SYS_Request(SYS_SysRequest_t _request)
{
	ErrorStatus _status= SUCCESS;
	switch(_request)
	{
		case ENABLE_POWER_SysRequest:
			config.system.rtePowerEnabled= true;
			break;
		case DISABLE_POWER_SysRequest:
			config.system.rtePowerEnabled= false;
			break;
		case ENABLE_STOP_MODE_SysRequest:
			config.system.rteStopModeDisabled= false;
			break;
		case DISABLE_STOP_MODE_SysRequest:
			config.system.rteStopModeDisabled= true;
			break;
		default:
			_status= ERROR;
			config.system.rteSysRequest= _request;
			break;
	}

	return _status;
}

ErrorStatus SYS_TLVRequest(TLV_t *_tlv)
{
	ErrorStatus _status= SUCCESS;
	_tlv->rl= 0;

	switch(_tlv->t)
	{
		default:
			_status= SYS_Request((SYS_SysRequest_t)_tlv->t);
			break;
	}

	return _status;
}

void SYS_Init(void)
{
	RTCWKUP_Init();
}

void SYS_Task(void)
{
	/*Extra awake cycle is needed because KeepAwake and Task are called independently.
	 * KeepAwake might already approved sleep condition but Task might just finish sleep inhibited job and switching to next job.
	 * We want to give the Task to check for next job before we sleep.*/

	static uint8_t _extraCycle= SYS_CFG_EXTRA_AWAKE_CYCLE;

	SYS_Watchdog_Clear();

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
		switch(config.system.rteSysRequest)
		{
			case SOFT_REBOOT_SysRequest:
				config.system.rteSysRequest= NONE_SysRequest;
				NVIC_SystemReset();
				break;
			case HARD_REBOOT_SysRequest:
				config.system.rteSysRequest= NONE_SysRequest;
				NVIC_SystemReset();
				break;
			case SOFT_SHUTDOWN_SysRequest:
				config.system.rteSysRequest= NONE_SysRequest;
				break;
			case HARD_SHUTDOWN_SysRequest:
				config.system.rteSysRequest= NONE_SysRequest;
				break;
			case PVD_BOR_SHUTDOWN_SysRequest:
				config.system.rteSysRequest= NONE_SysRequest;
				break;
			case SWITCH_BANK_SysRequest:
				config.system.rteSysRequest= NONE_SysRequest;
				SYS_JumpToProgram(config.system.programStartAddress, config.system.programLength, config.system.programChecksum);
				break;
			default:
				config.system.rteSysRequest= NONE_SysRequest;
				break;
		}

		if(false== config.system.rteStopModeDisabled)
		{
			SYSPWR_EnterStopMode2();
		}

		if(NULL!= SYSCLK_InitWakeupClock)
		{
			SYSCLK_InitWakeupClock();
		}
		_extraCycle= SYS_CFG_EXTRA_AWAKE_CYCLE;
	}
}
